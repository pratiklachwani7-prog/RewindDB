#include "rewinddb/database.hpp"

#include <algorithm>
#include <iterator>
#include <limits>
#include <mutex>
#include <utility>

using namespace std;

namespace rewinddb {
Revision Database::current_revision() const { shared_lock lock(mutex_); return revision_; }
namespace {

void validate_key(string_view key) {
    if (key.empty() || key.size() > Database::max_key_bytes) {
        throw Error(ErrorCode::invalid_key, "Key must contain 1..1024 bytes");
    }
}

optional<Entry> visible_entry(const Version& event) {
    if (event.kind == VersionKind::tombstone) {
        return nullopt;
    }
    return Entry{event.value, event.revision};
}

} // namespace

Revision Database::next_revision() const {
    if (revision_ == numeric_limits<Revision>::max()) {
        throw Error(ErrorCode::revision_exhausted, "Revision sequence is exhausted");
    }
    return revision_ + 1;
}

Revision Database::put(string_view key, string_view value) {
    unique_lock lock(mutex_);
    validate_key(key);
    if (value.size() > max_value_bytes) {
        throw Error(ErrorCode::value_too_large, "Value exceeds 1048576 bytes");
    }
    const auto next = next_revision();
    // Prepare the event before appending; commit the counter only after success.
    Version candidate{next, VersionKind::put, string(value)};
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        vector<Version> chain;
        chain.push_back(move(candidate));
        entries_.emplace(string(key), move(chain));
    } else {
        found->second.push_back(move(candidate));
    }
    revision_ = next;
    return next;
}

optional<Entry> Database::get(string_view key) const {
    shared_lock lock(mutex_);
    validate_key(key);
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return nullopt;
    }
    return visible_entry(found->second.back());
}

optional<Revision> Database::erase(string_view key) {
    unique_lock lock(mutex_);
    validate_key(key);
    const auto found = entries_.find(key);
    if (found == entries_.end() || found->second.back().kind == VersionKind::tombstone) {
        return nullopt;
    }
    const auto next = next_revision();
    found->second.push_back(Version{next, VersionKind::tombstone, {}});
    revision_ = next;
    return next;
}

optional<Entry> Database::get_at(string_view key, Revision revision) const {
    shared_lock lock(mutex_);
    validate_key(key);
    if (revision > revision_) {
        throw Error(ErrorCode::invalid_revision, "Requested revision exceeds database head");
    }
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return nullopt;
    }
    const auto& chain = found->second;
    const auto after = upper_bound(chain.begin(), chain.end(), revision,
                                   [](Revision boundary, const Version& event) {
                                       return boundary < event.revision;
                                   });
    if (after == chain.begin()) {
        return nullopt;
    }
    return visible_entry(*prev(after));
}

bool Database::exists(string_view key) const {
    shared_lock lock(mutex_);
    validate_key(key);
    const auto found = entries_.find(key);
    return found != entries_.end() && found->second.back().kind == VersionKind::put;
}

vector<Version> Database::history(string_view key) const {
    shared_lock lock(mutex_);
    validate_key(key);
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return {};
    }
    return found->second;
}

} // namespace rewinddb
