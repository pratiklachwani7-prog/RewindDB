#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

namespace rewinddb {

using Revision = std::uint64_t;

struct Entry {
    std::string value;
    Revision revision;
};

enum class ErrorCode { invalid_key, value_too_large, revision_exhausted };

class Error final : public std::runtime_error {
public:
    Error(ErrorCode code, const char* message) : std::runtime_error(message), code_(code) {}
    [[nodiscard]] ErrorCode code() const noexcept { return code_; }

private:
    ErrorCode code_;
};

// Single-thread confined, in-memory only. Returned entries own their bytes.
class Database final {
public:
    Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    [[nodiscard]] std::optional<Entry> get(std::string_view key) const;
    [[nodiscard]] Revision current_revision() const noexcept { return revision_; }

private:
    std::unordered_map<std::string, Entry> entries_;
    Revision revision_{0};
};

} // namespace rewinddb
