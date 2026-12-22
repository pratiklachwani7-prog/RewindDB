# Public API

The authorized public testing seam is `rewinddb::Database`. Tests and the example
call this exact API; no tests inspect the map or global counter directly.

```cpp
namespace rewinddb {
using namespace std;
using Revision = uint64_t;
struct Entry { string value; Revision revision; };
enum class VersionKind { put, tombstone };
struct Version { Revision revision; VersionKind kind; string value; };
enum class ErrorCode { invalid_key, value_too_large, revision_exhausted, invalid_revision };
class Error : public runtime_error { /* code() accessor; see actual header */ };
class Database {
public:
    Revision put(string_view key, string_view value);
    optional<Entry> get(string_view key) const;
    optional<Entry> get_at(string_view key, Revision revision) const;
    optional<Revision> erase(string_view key);
    bool exists(string_view key) const;
    vector<Version> history(string_view key) const;
    Revision current_revision() const noexcept;
};
}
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
No disk path constructor or open/close API exists in M3. Later persistence errors
will need typed I/O/corruption outcomes and an explicit failed/reopen lifecycle.

## Historical reads and history

HISTORY returns every event for the key in ascending revision order, or an empty
vector when never written. A tombstone has kind `tombstone` and an empty payload;
a PUT of an empty string has kind `put`. Returned vectors and strings are copies.
GET AT returns the value and its originating PUT revision at or before the given
global boundary. Validate keys first, then reject a revision greater than the
current head with `invalid_revision`, even for a missing key. Revision zero is a
valid empty boundary. Both APIs are read-only and preserve head/history.

The user requested `using namespace std;` style on 2026-12-22. Use it after
includes in implementation/test/example files and within namespace `rewinddb` in
the header, with four-space indentation and the existing attached-brace style.

Historical semantics are specified in [VERSIONING.md](VERSIONING.md). CLI command
grammar will be finalized in M11; binary data needs an explicit encoding there.
