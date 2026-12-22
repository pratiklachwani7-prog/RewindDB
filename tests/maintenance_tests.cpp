#include "rewinddb/persistent.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace std;
using namespace rewinddb;
void check(bool ok, const char* message) { if (!ok) throw runtime_error(message); }
struct Fixture {
    filesystem::path root;
    Fixture() {
        root = filesystem::temp_directory_path() / ("rewinddb-maintenance-" +
            to_string(chrono::steady_clock::now().time_since_epoch().count()));
        if (!filesystem::create_directory(root)) throw runtime_error("fixture collision");
    }
    ~Fixture() { error_code ignored; filesystem::remove_all(root, ignored); }
};
string bytes(const filesystem::path& path) {
    ifstream input(path, ios::binary);
    return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>());
}
int main() {
    try {
        Fixture fixture;
        const auto path = fixture.root / "compact.wal";
        {
            PersistentDatabase db(path);
            db.snapshot();
            const auto result = db.compact();
            check(result.removed_snapshot && result.after_bytes < result.before_bytes, "empty redundant checkpoint reclaimed");
            check(!db.compact().removed_snapshot, "empty repeat maintenance is a no-op");
        }
        {
            PersistentDatabase db(path);
            (void)db.put(string("a\0b", 3), string("one\0x", 5));
            (void)db.put("other", "");
            (void)db.put(string("a\0b", 3), "two");
            (void)db.erase(string("a\0b", 3));
            (void)db.put(string("a\0b", 3), "reborn");
            db.snapshot();
            const auto original = bytes(path);
            const auto result = db.compact();
            check(result.removed_snapshot && result.before_bytes > result.after_bytes && bytes(path) == original,
                  "only redundant checkpoint removed; authoritative WAL bytes unchanged");
            check(db.current_revision() == 5 && db.history(string("a\0b", 3)).size() == 4 &&
                  !db.get_at(string("a\0b", 3), 4) &&
                  db.get_at(string("a\0b", 3), 1)->value == string("one\0x", 5),
                  "full history, tombstone, recreation and binary bytes preserved");
            const auto repeated = db.compact();
            check(!repeated.removed_snapshot && repeated.before_bytes == repeated.after_bytes,
                  "maintenance is idempotent");
            cout << "reclaimed_bytes=" << result.before_bytes - result.after_bytes
                 << " elapsed_us=" << result.elapsed_us << '\n';
        }
        {
            PersistentDatabase db(path);
            check(db.current_revision() == 5 && db.history(string("a\0b", 3)).size() == 4,
                  "post-maintenance recovery retains all history");
        }
        for (auto point : {IoStage::compact_remove, IoStage::compact_removed}) {
            const auto failed_path = fixture.root / (point == IoStage::compact_remove ? "before.wal" : "after.wal");
            bool armed = false;
            {
                PersistentDatabase db(failed_path, {[&](IoStage stage) {
                    if (armed && stage == point) throw storage::StorageError(storage::Code::io, "injected maintenance failure");
                }, 65536});
                (void)db.put("key", "one"); db.snapshot(); armed = true;
                try { (void)db.compact(); throw runtime_error("fault not triggered"); }
                catch (const storage::StorageError& e) { check(e.code() == storage::Code::io, "fault code"); }
            }
            PersistentDatabase db(failed_path);
            check(db.get_at("key", 1)->value == "one", "interrupted maintenance recovers all events");
        }
        {
            PersistentDatabase db(path);
            db.snapshot();
            auto checkpoint = path; checkpoint += ".snapshot";
            { ofstream out(checkpoint, ios::binary | ios::trunc); out << "damaged"; }
            const auto original = bytes(path);
            try { (void)db.compact(); throw runtime_error("corrupt snapshot accepted"); }
            catch (const storage::StorageError& e) { check(e.code() == storage::Code::corrupt, "corruption code"); }
            check(bytes(path) == original && bytes(checkpoint) == "damaged", "corruption is preserved, never guessed away");
        }
        cout << "PASS maintenance\n"; return 0;
    } catch (const exception& error) { cerr << error.what() << '\n'; return 1; }
}
