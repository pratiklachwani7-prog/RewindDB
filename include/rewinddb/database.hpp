#pragma once

#include <cstddef>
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
    static constexpr std::size_t max_key_bytes = 1024;
    static constexpr std::size_t max_value_bytes = 1024 * 1024;

    Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    [[nodiscard]] Revision put(std::string_view key, std::string_view value);
    [[nodiscard]] std::optional<Entry> get(std::string_view key) const;
    [[nodiscard]] std::optional<Revision> erase(std::string_view key);
    [[nodiscard]] bool exists(std::string_view key) const;
    [[nodiscard]] Revision current_revision() const noexcept { return revision_; }

private:
    [[nodiscard]] Revision next_revision() const;
    std::unordered_map<std::string, Entry> entries_;
    Revision revision_{0};
};

} // namespace rewinddb
