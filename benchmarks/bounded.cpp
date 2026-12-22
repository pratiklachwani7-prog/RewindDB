#include "rewinddb/persistent.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <barrier>
#include <mutex>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif
using namespace std;
using namespace rewinddb;
using Clock = chrono::steady_clock;
struct OwnedDirectory {
    filesystem::path path;
    OwnedDirectory() {
        path = filesystem::temp_directory_path() / ("rewinddb-bench-" +
            to_string(Clock::now().time_since_epoch().count()));
        if (!filesystem::create_directory(path)) throw runtime_error("temporary fixture collision");
    }
    ~OwnedDirectory() { error_code error; filesystem::remove_all(path, error); }
};
template<class Action> double time_us(size_t count, Action action) {
    const auto start = Clock::now();
    action();
    return chrono::duration<double, micro>(Clock::now() - start).count() / static_cast<double>(count);
}
int main() {
    try {
        OwnedDirectory directory;
        const auto path = directory.path / "bounded.wal";
        vector<string> keys;
        for (int i = 0; i < 128; ++i) {
            string key(64, 'k');
            const auto suffix = to_string(i);
            key.replace(key.size() - suffix.size(), suffix.size(), suffix);
            keys.push_back(move(key));
        }
        auto fill = [&](auto& db) {
            for (int revision = 0; revision < 4; ++revision)
                for (const auto& key : keys) (void)db.put(key, string(63, 'v') + to_string(revision));
        };
        Database memory;
        cout << "metric,value,unit\n";
        cout << "put_memory," << time_us(512, [&] { fill(memory); }) << ",us/op\n";
        uint64_t sink = 0;
        constexpr size_t reads = 100000;
        cout << "get," << time_us(reads, [&] {
            for (size_t i = 0; i < reads; ++i) sink += memory.get(keys[i % keys.size()])->value.size();
        }) << ",us/op\n";
        cout << "get_at," << time_us(reads, [&] {
            for (size_t i = 0; i < reads; ++i) sink += memory.get_at(keys[i % keys.size()], 256)->revision;
        }) << ",us/op\n";
        cout << "history," << time_us(reads, [&] {
            for (size_t i = 0; i < reads; ++i) sink += memory.history(keys[i % keys.size()]).size();
        }) << ",us/op\n";
        {
            PersistentDatabase disk(path);
            cout << "put_wal," << time_us(512, [&] { fill(disk); }) << ",us/op\n";
        }
        auto opens = [&] {
            for (int i = 0; i < 5; ++i) {
                PersistentDatabase disk(path);
                if (disk.current_revision() != 512 || disk.history(keys[0]).size() != 4)
                    throw runtime_error("reopen lost history");
            }
        };
        cout << "open_wal," << time_us(5, opens) << ",us/open\n";
        {
            PersistentDatabase disk(path);
            cout << "snapshot," << time_us(1, [&] { disk.snapshot(); }) << ",us/snapshot\n";
        }
        cout << "open_snapshot," << time_us(5, opens) << ",us/open\n";
        auto checkpoint = path;
        checkpoint += ".snapshot";
        cout << "wal_size," << filesystem::file_size(path) << ",bytes\n";
        cout << "snapshot_size," << filesystem::file_size(checkpoint) << ",bytes\n";
        {
            PersistentDatabase disk(path);
            const auto compacted = disk.compact();
            cout << "compact," << compacted.elapsed_us << ",us/maintenance\n";
            cout << "compact_before," << compacted.before_bytes << ",bytes\n";
            cout << "compact_after," << compacted.after_bytes << ",bytes\n";
            if (!compacted.removed_snapshot || compacted.before_bytes <= compacted.after_bytes)
                throw runtime_error("maintenance did not reclaim redundant checkpoint");
        }
        cout << "open_after_compact," << time_us(5, opens) << ",us/open\n";
        cout << "wal_bytes_per_event," << static_cast<double>(filesystem::file_size(path)) / 512.0 << ",bytes/event\n";
        auto deletes = [&](auto& db) {
            for (size_t i = 0; i < 32; ++i) (void)db.put(keys[i], string(64, 'd'));
            return time_us(32, [&] {
                for (size_t i = 0; i < 32; ++i) {
                    const auto revision = db.erase(keys[i]);
                    if (!revision || *revision != i + 33) throw runtime_error("DELETE workload revision mismatch");
                }
            });
        };
        {
            Database deleting;
            cout << "delete_memory," << deletes(deleting) << ",us/op\n";
            if (deleting.get(keys[0]) || deleting.history(keys[0]).size() != 2)
                throw runtime_error("memory DELETE discarded history");
        }
        {
            PersistentDatabase deleting(directory.path / "deletes.wal");
            cout << "delete_wal," << deletes(deleting) << ",us/op\n";
            if (deleting.get(keys[0]) || deleting.history(keys[0]).size() != 2)
                throw runtime_error("persistent DELETE discarded history");
        }
        auto mixed = [&](auto& db) {
            const string anchor(64, 'a');
            (void)db.put(anchor, string(64, 'v'));
            barrier start(5);
            mutex failure_mutex;
            exception_ptr failure;
            vector<jthread> threads;
            auto guarded = [&](auto action) {
                start.arrive_and_wait();
                try { action(); }
                catch (...) { lock_guard lock(failure_mutex); if (!failure) failure = current_exception(); }
            };
            const auto begin = Clock::now();
            for (size_t writer = 0; writer < 2; ++writer) threads.emplace_back([&, writer] {
                guarded([&] {
                    for (size_t i = 0; i < 32; ++i) (void)db.put(keys[writer * 32 + i], string(64, 'c'));
                });
            });
            for (int reader = 0; reader < 2; ++reader) threads.emplace_back([&] {
                guarded([&] {
                    for (int i = 0; i < 128; ++i) {
                        const auto value = db.get(anchor);
                        if (!value || value->value != string(64, 'v')) throw runtime_error("mixed read mismatch");
                    }
                });
            });
            start.arrive_and_wait();
            threads.clear();
            const auto elapsed = chrono::duration<double>(Clock::now() - begin).count();
            if (failure) rethrow_exception(failure);
            if (db.current_revision() != 65) throw runtime_error("mixed write count mismatch");
            return 320.0 / elapsed;
        };
        {
            Database shared;
            cout << "mixed_memory," << mixed(shared) << ",operations/s\n";
        }
        {
            PersistentDatabase shared(directory.path / "mixed.wal");
            cout << "mixed_wal," << mixed(shared) << ",operations/s\n";
        }
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS usage{};
        if (!GetProcessMemoryInfo(GetCurrentProcess(), &usage, sizeof(usage)))
            throw runtime_error("cannot sample process memory");
        cout << "peak_working_set," << usage.PeakWorkingSetSize << ",bytes\n";
#else
        rusage usage{};
        if (getrusage(RUSAGE_SELF, &usage) != 0) throw runtime_error("cannot sample process memory");
        cout << "peak_working_set," << usage.ru_maxrss * 1024L << ",bytes\n";
#endif
        cout << "checksum," << sink << ",count\n";
        cout << "pointer_width," << sizeof(void*) * 8 << ",bits\n";
        return sink ? 0 : 1;
    } catch (const exception& error) { cerr << error.what() << '\n'; return 1; }
}
