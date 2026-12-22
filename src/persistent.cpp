#include "rewinddb/persistent.hpp"
#include "native_file.hpp"
#include "rewinddb/snapshot.hpp"
#include <algorithm>
#include <chrono>
#include <mutex>
using namespace std;
namespace rewinddb {
namespace {
thread_local const PersistentDatabase* callback_owner = nullptr;
struct CallbackScope {
    const PersistentDatabase* previous;
    explicit CallbackScope(const PersistentDatabase* owner) : previous(callback_owner) { callback_owner = owner; }
    ~CallbackScope() { callback_owner = previous; }
};
void reject_reentry(const PersistentDatabase* owner) {
    if (callback_owner == owner)
        throw storage::StorageError(storage::Code::failed, "Callback mutation/close reentry is forbidden");
}
}
PersistentDatabase::PersistentDatabase(const filesystem::path& path, IoOptions options)
    : options_(move(options)), path_(path) {
    auto hook = move(options_.hook);
    if (hook) options_.hook = [this, hook = move(hook)](IoStage stage) {
        CallbackScope scope(this);
        hook(stage);
    };
    if (options_.max_write_chunk == 0)
        throw storage::StorageError(storage::Code::io, "Write chunk must be positive");
    auto checkpoint = path;
    checkpoint += ".snapshot";
    if (!filesystem::exists(path) && filesystem::exists(checkpoint))
        throw storage::StorageError(storage::Code::corrupt, "Snapshot exists without its authoritative WAL");
    file_ = make_unique<detail::File>(path);
    if (file_->created()) {
        file_->append(storage::header(), options_);
        file_->sync(options_);
    }
    auto log = storage::read_log(path);
    if (filesystem::exists(checkpoint)) {
        const auto snapshot = storage::read_snapshot(checkpoint);
        if (snapshot.records.size() > log.records.size())
            throw storage::StorageError(storage::Code::corrupt, "Snapshot exceeds WAL history");
        for (size_t i = 0; i < snapshot.records.size(); ++i) {
            const auto& a = snapshot.records[i];
            const auto& b = log.records[i];
            if (a.key != b.key || a.event.revision != b.event.revision ||
                a.event.kind != b.event.kind || a.event.value != b.event.value)
                throw storage::StorageError(storage::Code::corrupt, "Snapshot and WAL disagree");
        }
        state_ = storage::rebuild(snapshot.records);
        for (size_t i = snapshot.records.size(); i < log.records.size(); ++i) {
            const auto& record = log.records[i];
            if (record.event.kind == VersionKind::put) (void)state_->put(record.key, record.event.value);
            else if (!state_->erase(record.key))
                throw storage::StorageError(storage::Code::corrupt, "Invalid suffix tombstone");
        }
    } else state_ = storage::rebuild(log.records);
}
PersistentDatabase::~PersistentDatabase() = default;
void PersistentDatabase::close() {
    reject_reentry(this);
    unique_lock lock(mutex_);
    file_.reset();
    state_.reset();
    closed_ = true;
}
shared_lock<shared_mutex> PersistentDatabase::read_lock() const {
    shared_lock<shared_mutex> lock(mutex_, defer_lock);
    if (callback_owner != this) lock.lock();
    return lock;
}
void PersistentDatabase::healthy() const {
    if (closed_ || !state_) throw storage::StorageError(storage::Code::closed, "Database is closed");
    if (failed_) throw storage::StorageError(storage::Code::failed, "Handle failed; reopen required");
}
unique_ptr<Database> PersistentDatabase::candidate() const {
    healthy();
    auto next = make_unique<Database>();
    next->entries_ = state_->entries_;
    next->revision_ = state_->revision_;
    return next;
}
void PersistentDatabase::commit(unique_ptr<Database> next, const storage::Record& record) {
    const auto frame = storage::encode(record);
    try {
        file_->append(frame, options_);
        file_->sync(options_);
        if (options_.hook) options_.hook(IoStage::after_sync);
        state_.swap(next);
    } catch (...) { failed_ = true; throw; }
}
Revision PersistentDatabase::put(string_view key, string_view value) {
    reject_reentry(this);
    unique_lock lock(mutex_);
    auto next = candidate();
    const auto revision = next->put(key, value);
    commit(move(next), {string(key), {revision, VersionKind::put, string(value)}});
    return revision;
}
optional<Revision> PersistentDatabase::erase(string_view key) {
    reject_reentry(this);
    unique_lock lock(mutex_);
    auto next = candidate();
    const auto revision = next->erase(key);
    if (revision) commit(move(next), {string(key), {*revision, VersionKind::tombstone, {}}});
    return revision;
}
optional<Entry> PersistentDatabase::get(string_view key) const { auto lock = read_lock(); healthy(); return state_->get(key); }
optional<Entry> PersistentDatabase::get_at(string_view key, Revision r) const { auto lock = read_lock(); healthy(); return state_->get_at(key, r); }
vector<Version> PersistentDatabase::history(string_view key) const { auto lock = read_lock(); healthy(); return state_->history(key); }
bool PersistentDatabase::exists(string_view key) const { auto lock = read_lock(); healthy(); return state_->exists(key); }
Revision PersistentDatabase::current_revision() const { auto lock = read_lock(); healthy(); return state_->current_revision(); }
RecoveryReport PersistentDatabase::inspect(const filesystem::path& path) {
    detail::File owner(path, false);
    const auto log = storage::read_log(path, true);
    const auto state = storage::rebuild(log.records);
    return {state->current_revision(), log.valid_bytes, log.incomplete_tail};
}
void PersistentDatabase::snapshot() {
    reject_reentry(this);
    unique_lock lock(mutex_);
    healthy();
    const auto bytes = storage::encode_snapshot(records());
    auto checkpoint = path_;
    checkpoint += ".snapshot";
    auto temporary = checkpoint;
    temporary += ".tmp-" + to_string(chrono::steady_clock::now().time_since_epoch().count());
    try {
        {
            detail::File temp(temporary);
            if (!temp.created()) throw storage::StorageError(storage::Code::io, "Temporary checkpoint exists");
            temp.append(bytes, options_);
            (void)storage::read_snapshot(temporary);
            temp.sync(options_);
        }
        if (options_.hook) options_.hook(IoStage::snapshot_replace);
        detail::replace_file(temporary, checkpoint);
        if (options_.hook) options_.hook(IoStage::snapshot_published);
    } catch (...) { failed_ = true; throw; }
}
RecoveryReport PersistentDatabase::repair_tail(const filesystem::path& path, const filesystem::path& evidence) {
    detail::File owner(path, false);
    const auto log = storage::read_log(path, true);
    const auto state = storage::rebuild(log.records);
    if (log.incomplete_tail) {
        error_code error;
        if (!filesystem::copy_file(path, evidence, filesystem::copy_options::none, error) || error)
            throw storage::StorageError(storage::Code::io, "Cannot preserve original tail evidence");
        detail::File backup(evidence, false);
        backup.sync({});
        owner.truncate(log.valid_bytes);
        owner.sync({});
    }
    return {state->current_revision(), log.valid_bytes, false};
}
vector<storage::Record> PersistentDatabase::records() const {
    vector<storage::Record> result;
    for (const auto& [key, chain] : state_->entries_)
        for (const auto& event : chain) result.push_back({key, event});
    sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.event.revision < b.event.revision; });
    return result;
}
MaintenanceResult PersistentDatabase::compact() {
    reject_reentry(this);
    unique_lock lock(mutex_);
    healthy();
    const auto started = chrono::steady_clock::now();
    auto checkpoint = path_;
    checkpoint += ".snapshot";
    const auto expected = records();
    try {
        const auto log = storage::read_log(path_);
        auto equal = [](const auto& a, const auto& b) {
            return a.key == b.key && a.event.revision == b.event.revision &&
                   a.event.kind == b.event.kind && a.event.value == b.event.value;
        };
        if (log.records.size() != expected.size() ||
            !std::equal(log.records.begin(), log.records.end(), expected.begin(), equal))
            throw storage::StorageError(storage::Code::corrupt, "WAL and active history disagree");
        const auto wal_bytes = filesystem::file_size(path_);
        uint64_t snapshot_bytes = 0;
        const bool present = filesystem::exists(checkpoint);
        if (present) {
            const auto snapshot = storage::read_snapshot(checkpoint);
            if (snapshot.records.size() > expected.size() ||
                !std::equal(snapshot.records.begin(), snapshot.records.end(), expected.begin(), equal))
                throw storage::StorageError(storage::Code::corrupt, "Checkpoint and retained history disagree");
            snapshot_bytes = filesystem::file_size(checkpoint);
            if (options_.hook) options_.hook(IoStage::compact_remove);
            error_code error;
            if (!filesystem::remove(checkpoint, error) || error)
                throw storage::StorageError(storage::Code::io, "Cannot remove redundant checkpoint");
            if (options_.hook) options_.hook(IoStage::compact_removed);
        }
        const auto elapsed = chrono::duration<double, micro>(chrono::steady_clock::now() - started).count();
        return {wal_bytes + snapshot_bytes, wal_bytes, elapsed, present};
    } catch (...) { failed_ = true; throw; }
}
}
