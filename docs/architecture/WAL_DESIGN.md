# Write-ahead log design

M5 implemented: PersistentDatabase, native RAII File, same v1 codec. Explicit
Database save/load remains a non-durable export API.

1. Validate input and reserve the next revision under exclusive write ownership.
2. Prepare the full owned logical event and all fallible memory needed to publish.
3. Encode and append one frame, handling short writes until complete or failed.
4. Synchronize the file through the native adapter: Windows `FlushFileBuffers`,
   POSIX `fsync` (platform implementation and errors must be tested).
5. Publish the event in memory without allocation; return its revision.

Implementation prepares a full candidate Database before writing, then swaps its
pointer only after sync. This conservative O(total history) write cost is measured
in M8. Failed handles reject all operations until reopen. IoOptions hooks/chunk
limits expose the native I/O boundary for controlled tests; defaults inject none.

An append or sync failure puts the handle in failed state; require recovery before
another mutation. An acknowledged durable write requires a successful OS sync.
Even an unacknowledged write can appear after recovery if its complete record
reached stable storage. Callers must tolerate that uncertainty; no transaction or
client retry deduplication is promised. File creation/publication also requires
platform-specific namespace durability; a generic stream flush is insufficient.

One process owns a WAL via native file ownership. M9 separately synchronizes threads
on each live instance across candidate construction, sync and publication. One mutation
per committed frame, no group commit or multi-key transaction initially.

Replay validates the full header and each frame. Revisions are sequential and
applied once into a fresh candidate state; publish only after successful recovery.
A second open from the same bytes reconstructs identical state and head revision.
See [storage layout](STORAGE_ENGINE.md) and [recovery](RECOVERY.md).

Durability is conditional on supported OS/filesystem and hardware honoring sync;
power-loss guarantees cannot be inferred from ordinary unit tests. Real process
kill tests complement deterministic short-write/sync-failure injection at M6.
