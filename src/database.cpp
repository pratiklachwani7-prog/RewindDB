#include "rewinddb/database.hpp"

#include <limits>
#include <utility>

namespace rewinddb {
namespace {

void validate_key(std::string_view key) {
    if (key.empty() || key.size() > Database::max_key_bytes) {
        throw Error(ErrorCode::invalid_key, "Key must contain 1..1024 bytes");
    }
}

} // namespace

Revision Database::next_revision() const {
    if (revision_ == std::numeric_limits<Revision>::max()) {
        throw Error(ErrorCode::revision_exhausted, "Revision sequence is exhausted");
    }
    return revision_ + 1;
}

Revision Database::put(std::string_view key, std::string_view value) {
    validate_key(key);
    if (value.size() > max_value_bytes) {
        throw Error(ErrorCode::value_too_large, "Value exceeds 1048576 bytes");
    }
    const auto next = next_revision();
    // All allocating work precedes replacement; commit the counter last.
    Entry candidate{std::string(value), next};
    const std::string owned_key(key);
    const auto found = entries_.find(owned_key);
    if (found == entries_.end()) {
        entries_.emplace(owned_key, std::move(candidate));
    } else {
        found->second.value.swap(candidate.value);
        found->second.revision = next;
    }
    revision_ = next;
    return next;
}

std::optional<Entry> Database::get(std::string_view key) const {
    validate_key(key);
    const auto found = entries_.find(std::string(key));
    if (found == entries_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::optional<Revision> Database::erase(std::string_view key) {
    validate_key(key);
    const auto found = entries_.find(std::string(key));
    if (found == entries_.end()) {
        return std::nullopt;
    }
    const auto next = next_revision();
    entries_.erase(found);
    revision_ = next;
    return next;
}

bool Database::exists(std::string_view key) const {
    validate_key(key);
    return entries_.contains(std::string(key));
}

} // namespace rewinddb
