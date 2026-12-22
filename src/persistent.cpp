#include "rewinddb/persistent.hpp"
#include "native_file.hpp"
using namespace std;
namespace rewinddb {
PersistentDatabase::PersistentDatabase(const filesystem::path& path, IoOptions options)
    : options_(move(options)) {
    if (options_.max_write_chunk == 0)
        throw storage::StorageError(storage::Code::io, "Write chunk must be positive");
    file_ = make_unique<detail::File>(path);
    if (file_->created()) {
        file_->append(storage::header(), options_);
        file_->sync(options_);
    }
    state_ = storage::rebuild(storage::read_log(path).records);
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
