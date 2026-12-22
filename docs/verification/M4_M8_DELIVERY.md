# M4-M8 local engineering evidence

2026-12-22 mission. Baseline `9141482`, main, clean. Publication excluded.
Formal owner acceptance of all milestones remains pending.

| Milestone | Implemented | Locally verified | Formally accepted | Blockers/qualifications |
|---|---|---|---|---|
| M4 Storage | Yes | Yes | Pending owner | Export is separate from the native durable writer |
| M5 WAL | Yes | Yes, Windows | Pending owner | POSIX execution/power-loss certification deferred |
| M6 Recovery | Yes | Yes, including process kills | Pending owner | No physical power-loss/allocator-failure certification |
| M7 Snapshots | Yes | Yes | Pending owner | Full WAL retained; 64 MiB capacity; no startup speedup claim |
| M8 Indexing | Yes | Yes, differential tests and measurements | Pending owner | Bounded warm workload, not capacity certification |

All five authorized local milestones were executed in order, with evidence and a
local commit before the next. No mandatory formal-acceptance label is inferred.
Total progress: M1-M8 implemented/locally verified; zero formally owner-accepted.
Exact next milestone is M9 Concurrency, requiring its own authorization/checkpoint.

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

## M8: measured index evaluation

Recorded three Release baseline trials before refactoring. Added an independent
linear reference-event scan compared against every historical boundary for long
binary keys after snapshot-plus-WAL reconstruction, deletions and recreation.
It passed before/after the optimization; no invented failing behavior is claimed
for a semantics-preserving performance change.

Transparent string_view hashing/equality now avoids temporary lookup strings;
owned key storage and per-key vectors/binary search remain. Three candidate
trials use exactly the same harness/dataset. Checksums and file sizes match.
Median GET/GET AT decreased about 25%, HISTORY about 10%; durable PUT did not
improve. Raw trials, limitations and commands: [benchmark report](../benchmarks/M8_REPORT.md).

Snapshot reopen remained slightly slower than WAL-only replay, so retain the
checkpoint for its verified semantics without claiming startup acceleration.
Full-candidate memory copying/native sync are still write costs; no new tree,
retention, transactional staging optimization or concurrency is introduced.

## Final verification and review

Serial Debug and Release builds pass strict warnings. Final CTest: **21/21 per
configuration**, zero failures (42 case executions). The count is registrations:
storage assertions group many golden/malformed/fault/recovery/index checks rather
than each being separately registered. All original 18 cases remain unchanged.
Both in-memory and persistent examples exit zero in both configurations.
Persistent demo reopens at revision 5 with historical `dark`, absent revision 3,
and full snapshot history plus the WAL suffix.

Commands executed through RTK:

```powershell
rtk proxy cmake --build build --parallel 1
rtk proxy ctest --test-dir build --output-on-failure
rtk proxy cmake --build build-release --parallel 1
rtk proxy ctest --test-dir build-release --output-on-failure
rtk proxy .\build\rewinddb_example.exe
rtk proxy .\build-release\rewinddb_example.exe
rtk proxy .\build\rewinddb_persistent_example.exe
rtk proxy .\build-release\rewinddb_persistent_example.exe
rtk proxy python scripts/check_docs.py
```

Direct review: bounded frame arithmetic, sequential revisions, immutable events,
exclusive process ownership, prepared memory before append, poison-on-I/O-error,
evidence before repair, validated closed temporary before replacement, exact
overlap validation, no WAL retirement. No independent reviewer was used. Staged
diff and pattern-based credential checks precede the final local commit.
Review regression cases also verify that an existing evidence destination refuses
repair without truncating the source, and snapshots with valid checksums but
unsupported version/retention floor are rejected with typed errors.

Deferred: Linux/MSVC execution, sanitizer/static-analyzer qualification beyond
strict warnings, true allocator failure injection, hardware power-cut tests,
Windows namespace/OneDrive power-loss certification, cold/large/concurrent
benchmarks. POSIX code exists but has not run here. These are evidence limits,
not passing claims. Public APIs remain thread confined.

## Documentation, learning and Git

Updated README/status/handover/roadmap, requirements/scope/acceptance traceability,
plan/test strategy, architecture/API/storage/versioning/WAL/recovery/index details,
stack/security, ADR 003, learning handbook and this record. Historical M1-M3 reports
were not rewritten. Human documents are checked for <=600 lines and local file
links; anchors/external URLs are not checked.
Final documentation check: 33 Markdown documents, longest 325 lines, all local
file targets resolve. All 17 learning topics retain Not Started status. The
original M1-M3 test file is byte-for-byte unchanged from `9141482`.

Five new learning topics (all Not Started), total 17: serialization/endianness/CRC;
native WAL ownership/publication; explicit recovery; full-history snapshot
replacement; bounded measurement/transparent hashing. Related prior entries were
updated; user learning is never inferred.

Modules: storage codec/error/Record/Log, PersistentDatabase, RecoveryReport,
private native File RAII, snapshot codec, persistent demo, owned crash worker/
harness and optional benchmark/CSV tools. Remaining code starts with M9 locking,
then M10 maintenance/retention; no such work begun.

Branch main, original history preserved. M4 `b183d31`, M5 `609ceff`, M6 `9928380`,
M7 `5b9e86c`; final M8 conventional commit contains this checkpoint (use `git log
-1` for exact SHA). No repository creation, push, authentication or hosted CI
operation attempted. Working tree is verified after commit. Formal owner
acceptance remains the next review step.
