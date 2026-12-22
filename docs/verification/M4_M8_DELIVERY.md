# M4-M8 local engineering evidence

2026-12-22 mission. Baseline `9141482`, main, clean. Publication excluded.
Formal owner acceptance of all milestones remains pending.

## M4: persistent storage

Implemented v1 IEEE CRC32/little-endian framed codec, bounded decoding, strict
validation and Database save/load. Export creates a new file exclusively and
never overwrites an existing target. Load reconstructs globally ordered history,
tombstones and next revision. Exports are explicit, not a live durable database.

Observed RED: IEEE CRC golden vector, then independent frame golden bytes failed
before their implementations. Independent golden vectors generated with Python
struct/zlib. Header CRC literal corrected against that independent generator.
Compile correction: ambiguous overloaded integer reader/writer split into a named
append helper. No final warnings accepted.

Tests: empty/missing files, no-overwrite, invalid parent, binary history, tombstone,
recreation/revision continuation, repeated load, every truncated byte position,
damaged fields/checksum/trailer, unsupported version, duplicate revisions and
impossible tombstone. Original 18 tests remain unchanged.

Debug and Release: 19/19 CTest registrations passed; examples exited zero in both
configurations. Strict warnings remain enabled; serial builds. Review: input
length checked before allocation; checked limits keep frame arithmetic bounded;
only fully validated sequential events are replayed. No crash durability claim.

Later milestone evidence is appended only after its own implementation/checks.

## M5: write-ahead logging

Implemented PersistentDatabase and private native RAII File adapter. Windows uses
CreateFileW sharing exclusion, WriteFile loops and FlushFileBuffers. POSIX source
uses flock/write/fsync; it has not been executed locally. Full candidate state is
allocated before encoding/append/sync; publication swaps an owned pointer and
cannot allocate. A failure during append/sync poisons the entire handle pending
reopen. Complete unacknowledged writes can appear on replay. No-op DELETE appends
nothing. Thread confinement remains; no cross-thread concurrency claim.

Observed RED: compiled WAL test failed with `native WAL not implemented`, then
passed after native adapter implementation. Compile corrections: friend belongs
to Database rather than Error; guard NOMINMAX against the toolchain definition.
No stale-binary test result was used as evidence after a failed compile.

Debug and Release: 19/19 registrations, both examples passed. Native tests force
one-byte writes, enforce second-writer exclusion, repeat replay, preserve binary
history/tombstones and inject write/sync failures. Hooks verify old head remains
visible until commit; failed handles reject reads and retries. After sync failure
the complete record reappears on reopen, consistent with uncertain acknowledgement.

Review limitation: candidate copying is O(total history) per mutation. Sync checks
OS-reported file-content synchronization, not physical power-loss certification
or namespace durability on every filesystem. Data remains local, no hosted checks.

## M6: crash recovery

Added inspect and explicit repair_tail APIs with exclusive ownership. Inspection
does not create missing files or mutate existing bytes. Default open rejects short
tails. Repair validates the committed prefix, copies/syncs original evidence to a
new non-overwritten path, then truncates/syncs to the exact verified boundary.
Complete record corruption is never silently repaired. Repeated repair/open is
idempotent and revision continuation preserves prior tombstones and binary data.

Observed RED: recovery inspection not implemented. After implementation, every
possible partial trailing-frame byte position is tested for strict refusal,
read-only inspection and explicit evidence-preserving repair. Debug and Release
20/20 registrations pass, including a separate process-kill test, plus examples.

Owned children are killed at before-write, partial-write, after-sync/before-memory
publication, and after-acknowledgement checkpoints. Reopening twice verifies the
expected head/history; the partial case explicitly repairs first. A separately
running child also verifies cross-process writer exclusion and lock release after
termination. Python standard library orchestrates only temporary owned fixtures;
Python is now needed for full tests, not for the database runtime.

Review: no automatic repair, no scanning past corrupted records, no power-failure
certification. A plausible short final frame is a repair candidate, not proof its
length was never damaged; callers retain original bytes before choosing repair.

## M7: full-history snapshots

ADR 003 specifies head/floor/version/checksum and native replacement. Snapshot
keeps every event and the complete WAL, validates overlap and replays only suffix
events. A lone snapshot never causes creation of a guessed empty WAL. Invalid
snapshots/conflicts fail closed. Files above the explicit 64 MiB snapshot capacity
are rejected, not pruned. Native temporary files remain as evidence after failure.

Observed RED: snapshot not implemented. Debug and Release 20/20 registrations
passed afterward. Both examples passed. Tests include independent empty-snapshot
golden bytes, empty/full/repeated snapshots, binary history/tombstones/recreation,
suffix replay, every truncated snapshot prefix, valid-checksum conflicting history,
replacement failure preserving the old checkpoint, orphan handling and missing WAL.
Process kills cover partial temporary write, before replace and after publication.

Review: thread confinement provides consistent capture. Windows replacement uses
MoveFileExW replace/write-through; POSIX source uses rename + directory fsync, not
locally executed. WAL retirement is deliberately absent. Startup still reads and
validates both files; no speedup is claimed before M8 measurement. No physical
power-failure or filesystem-wide atomicity certification is claimed.
