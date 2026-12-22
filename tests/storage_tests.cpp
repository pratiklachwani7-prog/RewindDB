#include "rewinddb/storage.hpp"
#include "rewinddb/persistent.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace std;
using namespace rewinddb;
namespace fs = filesystem;

void check(bool ok, const char* message) { if (!ok) throw runtime_error(message); }
template<class F> void error(storage::Code code, F action) {
    try { action(); } catch (const storage::StorageError& e) {
        check(e.code() == code, "wrong storage error"); return;
    }
    throw runtime_error("expected storage error");
}
struct Fixture {
    fs::path root;
    Fixture() {
        for (int i = 0; i < 100; ++i) {
            root = fs::temp_directory_path() / ("rewinddb-test-" +
                to_string(chrono::steady_clock::now().time_since_epoch().count()) + "-" + to_string(i));
            if (fs::create_directory(root)) return;
        }
        throw runtime_error("cannot create owned fixture");
    }
    ~Fixture() { error_code ignored; fs::remove_all(root, ignored); }
};
string unhex(string_view text) {
    string result;
    for (size_t i = 0; i < text.size(); i += 2)
        result.push_back(static_cast<char>(stoul(string(text.substr(i, 2)), nullptr, 16)));
    return result;
}
void golden() {
    check(storage::crc32("123456789") == 0xcbf43926U, "IEEE CRC golden vector");
    check(storage::header() == unhex("5257444257414c310100000056fedd7c"), "header golden bytes");
    check(storage::encode({"k", {1, VersionKind::put, "v"}}) ==
          unhex("2300000001010000000000000001000000010000006b76a6f9e1255257434f4d4d4954"),
          "independent frame golden bytes");
}
void persistence() {
    Fixture fixture;
    const auto path = fixture.root / "history.db";
    Database db;
    db.save(path);
    check(Database::load(path)->current_revision() == 0, "empty file initialization");
    error(storage::Code::io, [&] { db.save(path); });
    error(storage::Code::io, [&] { (void)Database::load(fixture.root / "missing"); });
    error(storage::Code::io, [&] { db.save(fixture.root / "missing" / "child"); });
    (void)db.put(string("a\0b", 3), string("v\0x", 3));
    (void)db.put("other", "");
    (void)db.erase(string("a\0b", 3));
    (void)db.put(string("a\0b", 3), "reborn");
    const auto data = fixture.root / "data.db";
    db.save(data);
    for (int i = 0; i < 2; ++i) {
        const auto reopened = Database::load(data);
        check(reopened->current_revision() == 4, "restored global head");
        const auto old = reopened->get_at(string("a\0b", 3), 1);
        check(old && old->value == string("v\0x", 3), "binary historical restore");
        check(!reopened->get_at(string("a\0b", 3), 3), "restored tombstone");
        check(reopened->history(string("a\0b", 3)).size() == 3, "all history restored");
        check(reopened->put("next", "value") == 5, "revision resumes after load");
    }
}
void malformed() {
    const auto valid = storage::header() + storage::encode({"k", {1, VersionKind::put, "v"}});
    for (size_t i = 0; i < valid.size(); ++i) {
        if (i == 16) continue; // A complete empty log is valid.
        istringstream input(valid.substr(0, i));
        error(i < 16 ? storage::Code::corrupt : storage::Code::incomplete_tail,
              [&] { (void)storage::read_log(input); });
    }
    for (size_t i : {size_t(0), size_t(12), size_t(16), size_t(20), size_t(21),
                     size_t(29), size_t(33), valid.size() - 1}) {
        auto damaged = valid;
        damaged[i] ^= 0x40;
        istringstream input(damaged);
        try { (void)storage::read_log(input); throw runtime_error("corruption accepted"); }
        catch (const storage::StorageError&) {}
    }
    auto unsupported = storage::header();
    unsupported[8] = 2;
    auto crc = storage::crc32(string_view(unsupported).substr(0, 12));
    for (int i = 0; i < 4; ++i) unsupported[12 + i] = static_cast<char>((crc >> (8 * i)) & 255U);
    istringstream input(unsupported);
    error(storage::Code::unsupported, [&] { (void)storage::read_log(input); });
    istringstream duplicate(valid + storage::encode({"k", {1, VersionKind::put, "again"}}));
    error(storage::Code::corrupt, [&] { (void)storage::read_log(duplicate); });
    istringstream impossible(storage::header() + storage::encode({"missing", {1, VersionKind::tombstone, {}}}));
    error(storage::Code::corrupt, [&] { (void)storage::rebuild(storage::read_log(impossible).records); });
}
void wal() {
    Fixture fixture;
    const auto path = fixture.root / "live.wal";
    {
        PersistentDatabase db(path, {{}, 1}); // Exercise the short-write loop.
        check(db.put(string("k\0x", 3), string("v\0x", 3)) == 1, "binary WAL PUT");
        error(storage::Code::locked, [&] { PersistentDatabase second(path); });
        const auto before = fs::file_size(path);
        check(!db.erase("missing") && fs::file_size(path) == before, "missing delete appends nothing");
        (void)db.put("other", "");
        (void)db.erase(string("k\0x", 3));
        (void)db.put(string("k\0x", 3), "reborn");
    }
    for (int i = 0; i < 2; ++i) {
        PersistentDatabase db(path);
        check(db.current_revision() == 4 && db.history(string("k\0x", 3)).size() == 3,
              "repeat replay restores exactly one copy of each event");
        const auto old = db.get_at(string("k\0x", 3), 1);
        check(old && old->value == string("v\0x", 3) && !db.get_at(string("k\0x", 3), 3),
              "WAL replay preserves binary history and tombstones");
    }
    for (const auto stage : {IoStage::write, IoStage::sync}) {
        bool armed = false;
        PersistentDatabase* active = nullptr;
        const auto failed_path = fixture.root / (stage == IoStage::write ? "write.wal" : "sync.wal");
        {
            PersistentDatabase db(failed_path, {[&](IoStage point) {
                if (armed && point == stage) {
                    check(active->current_revision() == 1, "uncommitted write must not be visible");
                    throw storage::StorageError(storage::Code::io, "injected I/O failure");
                }
            }, 3});
            active = &db;
            (void)db.put("k", "before");
            armed = true;
            error(storage::Code::io, [&] { (void)db.put("k", "after"); });
            error(storage::Code::failed, [&] { (void)db.get("k"); });
            error(storage::Code::failed, [&] { (void)db.put("k", "retry"); });
        }
        PersistentDatabase db(failed_path);
        check(db.current_revision() == (stage == IoStage::write ? 1U : 2U),
              "unacknowledged complete record may be recovered; absent append stays absent");
    }
}
int main() {
    try {
        golden(); persistence(); malformed(); wal();
        Fixture fixture;
        const auto path = fixture.root / "live.wal";
        {
            PersistentDatabase db(path);
            check(db.put("key", "old") == 1, "live WAL PUT");
            error(storage::Code::locked, [&] { PersistentDatabase second(path); });
        }
        PersistentDatabase reopened(path);
        check(reopened.get("key")->value == "old", "live WAL reopen");
        cout << "PASS storage\n"; return 0;
    }
    catch (const exception& e) { cerr << e.what() << '\n'; return 1; }
}
