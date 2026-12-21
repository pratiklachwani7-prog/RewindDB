# Public API

The authorized initial testing seam is `rewinddb::Database`. Tests and the example
call this exact API; no tests inspect the map or global counter directly.

```cpp
using Revision = std::uint64_t;
struct Entry { std::string value; Revision revision; };
enum class ErrorCode { invalid_key, value_too_large, revision_exhausted };
class Error : public std::runtime_error { /* code() accessor */ };
class Database {
public:
    Revision put(std::string_view key, std::string_view value);
    std::optional<Entry> get(std::string_view key) const;
    std::optional<Revision> erase(std::string_view key);
    bool exists(std::string_view key) const;
    Revision current_revision() const noexcept;
};
```

`put` returns the new revision. `erase` returns the deletion revision or absence
for a missing key. `get` returns an owned copy and never a dangling reference.
Empty values and embedded NUL bytes are supported. Keys are binary and case
sensitive; no Unicode normalization. Every key-taking operation rejects empty
keys or keys longer than 1,024 bytes. PUT rejects values longer than 1 MiB.

Domain validation throws `Error` with a stable code; callers must branch on code,
not message wording. Allocation errors propagate as `std::bad_alloc`. Validation,
overflow and allocation failure leave logical state unchanged. Missing keys are
normal optional results. No validation applies to `current_revision()`.

Database owns all state, has default construction/destruction and disallows copy
and move. Inputs need only live for the call. Use one thread or external locking.
No disk path constructor or open/close API exists in M2. Later persistence errors
will need typed I/O/corruption outcomes and an explicit failed/reopen lifecycle.

Future history API is specified in [VERSIONING.md](VERSIONING.md). CLI command
grammar will be finalized in M11; binary data needs an explicit encoding there.
