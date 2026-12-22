#include "rewinddb/persistent.hpp"
#include <atomic>
#include <algorithm>
#include <barrier>
#include <chrono>
#include <future>
#include <iostream>
#include <mutex>
#include <thread>
using namespace std;
using namespace rewinddb;
void check(bool ok, const char* message) { if (!ok) throw runtime_error(message); }
struct Fixture {
    filesystem::path root;
    Fixture() {
        root = filesystem::temp_directory_path() / ("rewinddb-threads-" +
            to_string(chrono::steady_clock::now().time_since_epoch().count()));
        if (!filesystem::create_directory(root)) throw runtime_error("fixture collision");
    }
    ~Fixture() { error_code ignored; filesystem::remove_all(root, ignored); }
};
template<class DB> void exercise(DB& db) {
    (void)db.put("anchor", "fixed");
    barrier start(6);
    mutex result_mutex;
    vector<Revision> revisions;
    exception_ptr failure;
    vector<jthread> threads;
    auto guarded = [&](auto action) {
        start.arrive_and_wait();
        try { action(); }
        catch (...) { lock_guard lock(result_mutex); if (!failure) failure = current_exception(); }
    };
    for (int writer = 0; writer < 2; ++writer) threads.emplace_back([&, writer] {
        guarded([&] {
            const auto key = "writer" + to_string(writer);
            for (int round = 0; round < 8; ++round) {
                const auto a = db.put(key, "one");
                const auto b = db.erase(key);
                const auto c = db.put(key, "two");
                check(b.has_value(), "writer-local live DELETE must succeed");
                lock_guard lock(result_mutex);
                revisions.insert(revisions.end(), {a, *b, c});
            }
        });
    });
    for (int reader = 0; reader < 3; ++reader) threads.emplace_back([&, reader] {
        guarded([&] {
            for (int round = 0; round < 64; ++round) {
                const auto old = db.get_at("anchor", 1);
                check(old && old->value == "fixed" && old->revision == 1, "stable historical boundary");
                const auto events = db.history("writer0");
                for (size_t i = 1; i < events.size(); ++i)
                    check(events[i - 1].revision < events[i].revision, "untorn immutable ordered history");
                if constexpr (requires { db.snapshot(); }) {
                    if (reader == 0 && round == 32) db.snapshot();
                    if (reader == 0 && round == 40) (void)db.compact();
                }
            }
        });
    });
    start.arrive_and_wait();
    threads.clear(); // Join all users before inspecting/destructing the object.
    if (failure) rethrow_exception(failure);
    sort(revisions.begin(), revisions.end());
    check(revisions.size() == 48 && db.current_revision() == 49, "expected bounded mutation count");
    for (size_t i = 0; i < revisions.size(); ++i)
        check(revisions[i] == i + 2, "unique contiguous global revisions under contention");
    check(db.history("writer0").size() == 24 && db.history("writer1").size() == 24,
          "no history lost under contention");
}
void coordinated_close(const filesystem::path& path) {
    promise<void> entered, release;
    auto entered_future = entered.get_future();
    auto gate = release.get_future().share();
    bool armed = false;
    PersistentDatabase db(path, {[&](IoStage stage) {
        if (armed && stage == IoStage::after_sync) { entered.set_value(); gate.wait(); }
    }, 65536});
    (void)db.put("key", "one");
    armed = true;
    auto writer = async(launch::async, [&] { return db.put("key", "two"); });
    if (entered_future.wait_for(chrono::seconds(5)) != future_status::ready) {
        release.set_value(); writer.get(); throw runtime_error("writer checkpoint not reached");
    }
    auto closer = async(launch::async, [&] { db.close(); });
    auto reader = async(launch::async, [&] {
        try { const auto value = db.get("key"); check(value && value->value == "two", "reader sees committed value"); }
        catch (const storage::StorageError& e) { check(e.code() == storage::Code::closed, "reader gets closed outcome"); }
    });
    const bool blocked = closer.wait_for(chrono::milliseconds(0)) == future_status::timeout;
    release.set_value();
    check(writer.get() == 2 && blocked, "close waits for active synchronized write");
    closer.get(); reader.get();
    PersistentDatabase reopened(path);
    check(reopened.current_revision() == 2, "coordinated shutdown retains commit");
}
int main() {
    try {
        Fixture fixture;
        Database memory;
        exercise(memory);
        {
            PersistentDatabase disk(fixture.root / "threads.wal");
            exercise(disk);
        }
        {
            PersistentDatabase disk(fixture.root / "threads.wal");
            check(disk.current_revision() == 49 && disk.history("writer0").size() == 24,
                  "concurrent WAL order survives restart");
        }
        coordinated_close(fixture.root / "coordinated.wal");
        PersistentDatabase db(fixture.root / "close.wal");
        (void)db.put("key", "one");
        db.close();
        db.close();
        try { (void)db.get("key"); throw runtime_error("closed handle accepted read"); }
        catch (const storage::StorageError& e) { check(e.code() == storage::Code::closed, "closed code"); }
        PersistentDatabase reopened(fixture.root / "close.wal");
        check(reopened.get("key")->value == "one", "close retains acknowledged state");
        cout << "PASS concurrency\n";
        return 0;
    } catch (const exception& error) { cerr << error.what() << '\n'; return 1; }
}
