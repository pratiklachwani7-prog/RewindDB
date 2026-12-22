#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace rewinddb {

using namespace std;

using Revision = uint64_t;

struct Entry {
    string value;
    Revision revision;
};

enum class VersionKind { put, tombstone };

struct Version {
    Revision revision;
    VersionKind kind;
    string value;
};

enum class ErrorCode {
    invalid_key,
    value_too_large,
    revision_exhausted,
    invalid_revision
};

class Error final : public runtime_error {
public:
    Error(ErrorCode code, const char* message) : runtime_error(message), code_(code) {}
    [[nodiscard]] ErrorCode code() const noexcept { return code_; }

private:
    ErrorCode code_;
};

// Instance calls are synchronized; join users before destruction. In-memory only.
// Stored version chains are append-only; no implicit history retention cutoff.
class Database final {
public:
    static constexpr size_t max_key_bytes = 1024;
    static constexpr size_t max_value_bytes = 1024 * 1024;

    Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    void save(const filesystem::path& path) const;
    [[nodiscard]] static unique_ptr<Database> load(const filesystem::path& path);

    [[nodiscard]] Revision put(string_view key, string_view value);
    [[nodiscard]] optional<Entry> get(string_view key) const;
    // Valid boundaries are 0..current_revision(); future boundaries are errors.
    [[nodiscard]] optional<Entry> get_at(string_view key, Revision revision) const;
    [[nodiscard]] optional<Revision> erase(string_view key);
    [[nodiscard]] bool exists(string_view key) const;
    [[nodiscard]] vector<Version> history(string_view key) const; // Oldest first, including tombstones.
    [[nodiscard]] Revision current_revision() const;

private:
    [[nodiscard]] Revision next_revision() const;
    friend class PersistentDatabase;
    struct KeyHash {
        using is_transparent = void;
        size_t operator()(string_view key) const noexcept { return hash<string_view>{}(key); }
    };
    unordered_map<string, vector<Version>, KeyHash, equal_to<>> entries_;
    Revision revision_{0};
    mutable shared_mutex mutex_;
};

} // namespace rewinddb
