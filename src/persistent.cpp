#include "rewinddb/persistent.hpp"
#include "native_file.hpp"
#include "rewinddb/snapshot.hpp"
#include <algorithm>
#include <chrono>
using namespace std;
namespace rewinddb {
PersistentDatabase::PersistentDatabase(const filesystem::path& path, IoOptions options)
    : options_(move(options)), path_(path) {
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
void PersistentDatabase::healthy() const {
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
    auto next = candidate();
    const auto revision = next->put(key, value);
    commit(move(next), {string(key), {revision, VersionKind::put, string(value)}});
    return revision;
}
optional<Revision> PersistentDatabase::erase(string_view key) {
    auto next = candidate();
    const auto revision = next->erase(key);
    if (revision) commit(move(next), {string(key), {*revision, VersionKind::tombstone, {}}});
    return revision;
}
optional<Entry> PersistentDatabase::get(string_view key) const { healthy(); return state_->get(key); }
optional<Entry> PersistentDatabase::get_at(string_view key, Revision r) const { healthy(); return state_->get_at(key, r); }
vector<Version> PersistentDatabase::history(string_view key) const { healthy(); return state_->history(key); }
bool PersistentDatabase::exists(string_view key) const { healthy(); return state_->exists(key); }
Revision PersistentDatabase::current_revision() const { healthy(); return state_->current_revision(); }
RecoveryReport PersistentDatabase::inspect(const filesystem::path& path) {
    detail::File owner(path, false);
    const auto log = storage::read_log(path, true);
    const auto state = storage::rebuild(log.records);
    return {state->current_revision(), log.valid_bytes, log.incomplete_tail};
}
void PersistentDatabase::snapshot() {
    healthy();
    vector<storage::Record> records;
    for (const auto& [key, chain] : state_->entries_)
        for (const auto& event : chain) records.push_back({key, event});
    sort(records.begin(), records.end(), [](const auto& a, const auto& b) {
        return a.event.revision < b.event.revision;
    });
    const auto bytes = storage::encode_snapshot(records);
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
}
