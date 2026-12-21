#include "rewinddb/database.hpp"

namespace rewinddb {

std::optional<Entry> Database::get(std::string_view key) const {
    const auto found = entries_.find(std::string(key));
    if (found == entries_.end()) {
        return std::nullopt;
    }
    return found->second;
}

} // namespace rewinddb
