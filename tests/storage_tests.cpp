#include "rewinddb/storage.hpp"
#include "rewinddb/persistent.hpp"
#include "rewinddb/snapshot.hpp"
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
void recovery() {
    Fixture fixture;
    const auto path = fixture.root / "recovery.wal";
    Database source;
    (void)source.put("a", "one");
    (void)source.put("b", "x");
    (void)source.erase("a");
    source.save(path);
    const auto report = PersistentDatabase::inspect(path);
    check(report.head == 3 && !report.incomplete_tail, "inspect valid committed history");
    const auto size = fs::file_size(path);
    const auto frame = storage::encode({"a", {4, VersionKind::put, "reborn"}});
    for (size_t cut = 1; cut < frame.size(); ++cut) {
        const auto partial = fixture.root / ("partial-" + to_string(cut));
        fs::copy_file(path, partial);
        { ofstream out(partial, ios::binary | ios::app); out.write(frame.data(), static_cast<streamsize>(cut)); }
        error(storage::Code::incomplete_tail, [&] { PersistentDatabase db(partial); });
        check(fs::file_size(partial) == size + cut, "strict open must not truncate");
        const auto inspected = PersistentDatabase::inspect(partial);
        check(inspected.head == 3 && inspected.valid_bytes == size && inspected.incomplete_tail,
              "inspect identifies the exact valid committed prefix");
        const auto backup = fixture.root / ("evidence-" + to_string(cut));
        const auto repaired = PersistentDatabase::repair_tail(partial, backup);
        check(repaired.head == 3 && !repaired.incomplete_tail && fs::file_size(backup) == size + cut,
              "repair preserves evidence and valid history");
        check(!PersistentDatabase::repair_tail(partial, backup).incomplete_tail,
              "repeated repair of a complete file is idempotent");
        PersistentDatabase db(partial);
        check(!db.get("a") && db.get_at("a", 1)->value == "one" && db.put("a", "new") == 4,
              "repair retains tombstones, history and revision continuation");
    }
    const auto blocked = fixture.root / "blocked-tail.wal";
    fs::copy_file(path, blocked);
    { ofstream out(blocked, ios::binary | ios::app); out.write(frame.data(), 3); }
    error(storage::Code::io, [&] { (void)PersistentDatabase::repair_tail(blocked, path); });
    check(fs::file_size(blocked) == size + 3 && Database::load(path)->current_revision() == 3,
          "failed evidence preservation must not truncate source or overwrite evidence");
    const auto corrupt = fixture.root / "corrupt.wal";
    fs::copy_file(path, corrupt);
    { fstream out(corrupt, ios::binary | ios::in | ios::out); out.seekp(22); out.put('\x40'); }
    error(storage::Code::corrupt, [&] { (void)PersistentDatabase::repair_tail(corrupt, fixture.root / "no-evidence"); });
    check(!fs::exists(fixture.root / "no-evidence") && fs::file_size(corrupt) == size,
          "complete corruption must never be repaired or truncated");
    error(storage::Code::io, [&] { (void)PersistentDatabase::inspect(fixture.root / "absent"); });
    check(!fs::exists(fixture.root / "absent"), "inspection never creates a missing file");
}
void snapshots() {
    check(storage::encode_snapshot({}) == unhex(
          "52574442534e503101000000000000000000000000000000000000005257444257414c310100000056fedd7c2f64d48d"),
          "independent empty snapshot golden bytes");
    Fixture fixture;
    const auto path = fixture.root / "snapshot.wal";
    const auto checkpoint = fs::path(path.string() + ".snapshot");
    {
        PersistentDatabase db(path);
        db.snapshot();
        check(storage::read_snapshot(checkpoint).head == 0, "empty snapshot is published");
        (void)db.put(string("a\0b", 3), string("v\0x", 3));
        (void)db.put("other", "");
        (void)db.erase(string("a\0b", 3));
        (void)db.put(string("a\0b", 3), "reborn");
        const auto wal_size = fs::file_size(path);
        db.snapshot();
        check(fs::file_size(path) == wal_size && storage::read_snapshot(checkpoint).head == 4,
              "snapshot must retain the full unchanged WAL");
        (void)db.put("suffix", "new");
    }
    for (int i = 0; i < 2; ++i) {
        PersistentDatabase db(path);
        check(db.current_revision() == 5 && db.get("suffix")->value == "new" &&
              db.get_at(string("a\0b", 3), 1)->value == string("v\0x", 3) &&
              !db.get_at(string("a\0b", 3), 3) && db.history(string("a\0b", 3)).size() == 3,
              "snapshot plus suffix must preserve every historical answer without duplicates");
    }
    ifstream original(checkpoint, ios::binary);
    const string bytes((istreambuf_iterator<char>(original)), istreambuf_iterator<char>());
    original.close();
    for (const size_t field : {size_t(8), size_t(20)}) {
        auto future = bytes;
        ++future[field];
        const auto crc = storage::crc32(string_view(future).substr(0, future.size() - 4));
        for (int i = 0; i < 4; ++i)
            future[future.size() - 4 + static_cast<size_t>(i)] = static_cast<char>((crc >> (8 * i)) & 255U);
        { ofstream out(checkpoint, ios::binary | ios::trunc); out << future; }
        error(storage::Code::unsupported, [&] { PersistentDatabase db(path); });
    }
    for (size_t cut = 0; cut < bytes.size(); ++cut) {
        { ofstream out(checkpoint, ios::binary | ios::trunc); out.write(bytes.data(), static_cast<streamsize>(cut)); }
        error(storage::Code::corrupt, [&] { PersistentDatabase db(path); });
    }
    { ofstream out(checkpoint, ios::binary | ios::trunc); out << bytes; }
    auto other = storage::read_snapshot(checkpoint).records;
    other[0].event.value = "conflicting";
    { ofstream out(checkpoint, ios::binary | ios::trunc); out << storage::encode_snapshot(other); }
    error(storage::Code::corrupt, [&] { PersistentDatabase db(path); });

    const auto absent_wal = fixture.root / "absent.wal";
    { ofstream out(fs::path(absent_wal.string() + ".snapshot"), ios::binary);
      out << storage::encode_snapshot({}); }
    error(storage::Code::corrupt, [&] { PersistentDatabase db(absent_wal); });
    check(!fs::exists(absent_wal), "opening a lone snapshot must not create or guess a WAL");

    const auto failed_path = fixture.root / "publication.wal";
    bool armed = false;
    {
        PersistentDatabase db(failed_path, {[&](IoStage stage) {
            if (armed && stage == IoStage::snapshot_replace)
                throw storage::StorageError(storage::Code::io, "replacement failure");
        }, 65536});
        (void)db.put("key", "one");
        db.snapshot();
        (void)db.put("key", "two");
        armed = true;
        error(storage::Code::io, [&] { db.snapshot(); });
        check(storage::read_snapshot(fs::path(failed_path.string() + ".snapshot")).head == 1,
              "failed replacement must preserve prior snapshot");
    }
    {
        PersistentDatabase db(failed_path);
        check(db.current_revision() == 2 && db.get_at("key", 1)->value == "one",
              "orphan temporary must not prevent snapshot-plus-WAL recovery");
        db.snapshot();
        db.snapshot();
    }
}
void index_equivalence() {
    Fixture fixture;
    const auto path = fixture.root / "index.wal";
    vector<storage::Record> reference;
    vector<string> keys;
    for (int i = 0; i < 16; ++i) keys.push_back(string(80, 'k') + '\0' + to_string(i));
    {
        PersistentDatabase db(path);
        auto put = [&](const string& key, string value) {
            const auto expected = static_cast<Revision>(reference.size()) + 1;
            check(db.put(key, value) == expected, "index workload global revision");
            reference.push_back({key, {expected, VersionKind::put, move(value)}});
        };
        for (int round = 0; round < 3; ++round) {
            for (const auto& key : keys) put(key, string("v\0", 2) + to_string(round));
            if (round == 0) db.snapshot();
        }
        for (size_t i = 0; i < keys.size(); i += 3) {
            const auto expected = static_cast<Revision>(reference.size()) + 1;
            check(db.erase(keys[i]) == expected, "index tombstone revision");
            reference.push_back({keys[i], {expected, VersionKind::tombstone, {}}});
        }
        for (size_t i = 0; i < keys.size(); i += 6) put(keys[i], "");
    }
    for (int pass = 0; pass < 2; ++pass) {
        PersistentDatabase db(path);
        for (const auto& key : keys) {
            for (Revision boundary = 0; boundary <= reference.size(); ++boundary) {
                optional<Entry> expected;
                for (const auto& record : reference) {
                    if (record.key == key && record.event.revision <= boundary) {
                        if (record.event.kind == VersionKind::tombstone) expected.reset();
                        else expected = Entry{record.event.value, record.event.revision};
                    }
                }
                const auto actual = db.get_at(key, boundary);
                check(actual.has_value() == expected.has_value(), "index differential presence");
                if (actual) check(actual->value == expected->value && actual->revision == expected->revision,
                                  "index differential historical value");
            }
            const auto events = db.history(key);
            size_t index = 0;
            for (const auto& record : reference) if (record.key == key) {
                check(index < events.size() && events[index].revision == record.event.revision &&
                      events[index].kind == record.event.kind && events[index].value == record.event.value,
                      "index differential full history");
                ++index;
            }
            check(index == events.size(), "index history has no extra records");
        }
    }
}
int main() {
    try {
        golden(); persistence(); malformed(); wal(); recovery(); snapshots(); index_equivalence();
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
