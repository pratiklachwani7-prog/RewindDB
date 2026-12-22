# Public API

M15 packages the static API as `RewindDB::rewinddb` and the CLI adapter as
`RewindDB::rewinddb_cli_support`. Public installed-consumer tests exercise history,
snapshot/reopen/maintenance and the CLI adapter after prefix relocation. See
[build/install](../release/BUILD_AND_INSTALL.md); no engine API/format change.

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
    Revision current_revision() const;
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
and move. Inputs need only live for the call. Instance calls are synchronized;
join all users before destruction. See [concurrency](CONCURRENCY.md).
Database stays in-memory; persistent lifecycle is a separate wrapper below.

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

## M4-M8 persistence and recovery API

Include `rewinddb/storage.hpp` for codec/error definitions and
`rewinddb/persistent.hpp` for the live database. These are real APIs, not CLI syntax.

- `Database::save(path) const`: exclusive new-file full-history export. Refuses
  overwrite, checks writes/close, preserves partial output after failure. No native
  sync or live-write durability claim for this API.
- `Database::load(path)`: static factory returning `unique_ptr<Database>` after
  strict format/sequence/checksum/tombstone validation. Missing files are errors.
- `PersistentDatabase(path, IoOptions = {})`: creates a new WAL or strictly opens
  existing storage, obtains exclusive process ownership for its lifetime, validates
  optional `<path>.snapshot` against the WAL and reconstructs state. Noncopyable.
- PUT/GET/GET AT/DELETE/EXISTS/HISTORY/current_revision use the established value
  contracts. Mutations prepare memory before append/native sync, publish afterward.
  Append/sync/publication-hook failure poisons all operations until reopen.
- `snapshot()`: publish a validated full-history checkpoint; full WAL retained.
  Explicit 64 MiB snapshot capacity; failure never silently prunes history.
- Static `inspect(path)`: inspect WAL under exclusive ownership without creating,
  truncating or modifying bytes. Returns head/valid_bytes/incomplete_tail. It
  reports WAL health, not a claim that any adjacent snapshot is valid.
- Static `repair_tail(path, evidence)`: explicit action only; validate prefix,
  copy/sync original evidence to a new path, then truncate/sync source. Complete
  corrupt records refuse repair. No-op if no short tail remains.

`storage::StorageError::code()` distinguishes io, corrupt, unsupported,
incomplete_tail, locked, failed and closed. Native OS details are not a portable contract.
Allocation failures before file mutation leave the prior logical state intact.
An I/O error can leave an uncertain complete record or partial tail on disk.
Complete unacknowledged records may reappear on reopen; no retry deduplication.

IoOptions exposes optional native-stage callbacks and bounded write chunk sizes
for owned fault tests. Default has no hooks. Callbacks must not reenter mutation,
snapshot or maintenance. Instance calls are synchronized; no multi-key transactions.
File-content sync/namespace limitations are in [WAL](WAL_DESIGN.md) and
[snapshot ADR](../adr/003-snapshot-publication.md); power-loss certification is absent.

M9 adds idempotent close(), which waits for active calls and makes later operations
return the typed closed error. Do not race destruction with object use. Read-only
same-owner fault-hook observations are supported; mutation/close reentry is refused.
M10 compact() returns before_bytes, after_bytes, elapsed_us and removed_snapshot;
it validates the full retained WAL and optional checkpoint, reclaims only the
duplicate checkpoint and never prunes events. [Maintenance contract](COMPACTION.md).
