#pragma once
#include "rewinddb/storage.hpp"
#include <functional>
namespace rewinddb {
using namespace std;
namespace detail { class File; }
enum class IoStage { write, sync, after_sync, snapshot_replace, snapshot_published, compact_remove, compact_removed };
struct MaintenanceResult {
    uint64_t before_bytes;
    uint64_t after_bytes;
    double elapsed_us;
    bool removed_snapshot;
};
struct RecoveryReport {
    Revision head;
    uint64_t valid_bytes;
    bool incomplete_tail;
};
struct IoOptions {
    function<void(IoStage)> hook;
    size_t max_write_chunk{65536};
};
class PersistentDatabase final {
public:
    explicit PersistentDatabase(const filesystem::path& path, IoOptions options = {});
    ~PersistentDatabase();
    void close();
    static RecoveryReport inspect(const filesystem::path& path);
    static RecoveryReport repair_tail(const filesystem::path& path, const filesystem::path& evidence);
    PersistentDatabase(const PersistentDatabase&) = delete;
    PersistentDatabase& operator=(const PersistentDatabase&) = delete;
    Revision put(string_view key, string_view value);
    optional<Revision> erase(string_view key);
    optional<Entry> get(string_view key) const;
    optional<Entry> get_at(string_view key, Revision revision) const;
    vector<Version> history(string_view key) const;
    bool exists(string_view key) const;
    Revision current_revision() const;
    void snapshot();
    MaintenanceResult compact();
private:
    shared_lock<shared_mutex> read_lock() const;
    void healthy() const;
    unique_ptr<Database> candidate() const;
    void commit(unique_ptr<Database> next, const storage::Record& record);
    vector<storage::Record> records() const;
    unique_ptr<detail::File> file_;
    unique_ptr<Database> state_;
    IoOptions options_;
    bool failed_{false};
    filesystem::path path_;
    mutable shared_mutex mutex_;
    bool closed_{false};
};
}
