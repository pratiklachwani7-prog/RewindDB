# Software Requirements Specification

Final-mission review: [requirements/evidence/owner decisions](../verification/OWNER_ACCEPTANCE_REVIEW.md).
No requirement is waived by that review. M14 and conditional M15 candidate work
are now explicitly authorized; [recorded scope](../plans/FINAL_PHASE_PLAN.md).
The target is an experimental educational preview; no formal acceptance follows
from that authority. [Candidate release gates](../release/ACCEPTANCE_MATRIX.md).

Current authorized extension: M9-M13 concurrency, full-history maintenance, real
CLI, bounded benchmark evidence and automated checks. PUBLIC publication is now
explicitly approved. Formal owner acceptance remains pending independently.
See [concurrency](../architecture/CONCURRENCY.md), [maintenance](../architecture/COMPACTION.md),
[CLI](../architecture/CLI.md) and [CI](../architecture/CI.md).

Status: baseline established 2026-12-21, extended through authorized M9-M13 on 2026-12-23.

## Problem and purpose

Overwrite-based key-value stores discard the prior value when a key changes.
Developers investigating configuration changes, reproducing bugs, or comparing
past states need an explicit history rather than an application-maintained audit
trail. RewindDB will associate mutations with ordered revisions and retain values
and deletion markers so a caller can reconstruct a key at a previous revision.

The project demonstrates storage layout, indexing, recovery, synchronization and
measurement by implementing its own engine. It does not wrap another database.
The M2 executable held current values in memory. M3 retains all mutation events
in memory and exposes historical lookup. M4-M8 add explicit export/import and a
native WAL-backed wrapper with strict recovery, full-history snapshots and measured indexing.

## Functional requirements

| ID | Requirement and contract | Milestone |
|---|---|---|
| F01 | PUT accepts a nonempty binary key and binary value, returns a new global revision, and replaces the latest value. Identical writes also advance revision. | M2 |
| F02 | GET returns an owned value plus its last mutation revision; a missing key returns absence. | M2 |
| F03 | DELETE removes a live key and returns its deletion revision. Missing deletion returns absence and does not advance revision. | M2 |
| F04 | EXISTS reports current presence. Empty values are present. | M2 |
| F05 | Successful mutations receive contiguous uint64 revisions starting at 1; reads and rejected mutations do not advance revision. | M2 |
| F06 | Empty keys and keys above 1,024 bytes are invalid. Values above 1,048,576 bytes are invalid. Errors leave state unchanged. | M2 |
| F07 | Preserve immutable mutation history including tombstones. GET AT r selects the latest key mutation at or before r; zero means empty and future revisions are invalid, even for missing keys. HISTORY returns owned ascending events. | M3 |
| F08 | Reopen reconstructs all retained revisions and resumes numbering without reuse. | M4-M6 |
| F09 | WAL appends precede visibility; acknowledged durable writes survive supported recovery conditions. Validate every record and format version. | M4-M6 |
| F10 | Recover a verified committed prefix; detect incomplete tails and refuse corruption. Recovery is idempotent and reports repairs. | M6 |
| F11 | Snapshots preserve retained history and use validated loading plus crash-safe publication. | M7 |
| F12 | Operations on one database become linearizable across threads; writes serialize revision assignment and publication. | M9 |
| F13 | Compaction preserves all retained historical answers. Any retention cutoff is explicit and enforced in queries. | M10 |
| F14 | CLI adapts the same API, explains errors, and implements consistent GET key AT revision and HISTORY key syntax. | M11 |

LIST/SCAN is deferred: no initial requirement needs ordering or enumeration.
An ordered scan contract, including pagination and snapshot consistency, must be
approved in an updated baseline before implementation.

## Non-functional requirements

| ID | Requirement and measurable acceptance |
|---|---|
| N01 Correctness | Every implemented requirement has public API tests; no known failing required test at delivery. |
| N02 Durability | No durability claim before platform sync and fault/restart tests; M2 loses state on process exit. |
| N03 Crash safety | M6 fault tests distinguish short tails, damaged records and unsupported versions; no silent data loss. |
| N04 Performance | Document complexity now; report measured latency and workload at M12. No numeric service target yet. |
| N05 Resources | No Docker or mandatory network dependency; builds support one compiler job; default tests use small fixtures and no timing thresholds. |
| N06 Storage | Measure bytes per retained mutation at M12; never silently discard history to meet a size target. |
| N07 Portability | C++20 and CMake; verify Windows locally and Linux through CI when available. Report untested environments explicitly. |
| N08 Reliability | Validation failures do not mutate state; revision overflow is rejected; allocation failures propagate with unchanged logical state. |
| N09 Maintainability | Separate public API, implementation, example and tests; strict warnings; documents under 600 lines where practical. |
| N10 Security | Treat inputs/files as untrusted; bound lengths before allocation, use owned data, never execute stored content. No network listener. |
| N11 Testability | Deterministic public seams, bounded fixtures, reproducible CTest commands and recorded RED/GREEN evidence. |

## Consistency and lifecycle

M9 synchronizes public instance calls with shared/exclusive locks; destruction
requires users joined first. Separate instances are independent. Revisions are global within
one object, reset with a new in-memory instance, and are logical sequence numbers,
not wall-clock timestamps. PersistentDatabase restores numbering/history on open;
Database remains volatile unless explicitly exported/loaded.
Details: [versioning](../architecture/VERSIONING.md).

## Change control

The mission authorizes the foundation and bounded initial core. The user's
additional instruction authorizes GitHub repository creation, commits and push.
Advanced milestones require their own implementation checkpoint. Material scope
changes update requirements, ADRs, acceptance criteria and plan before code.
The 2026-12-22 mission explicitly authorizes M3 local work and local commits;
formal owner acceptance of M1-M3 remains a separate decision. Publication is not
retried while the previously recorded credential failure is unresolved.
The subsequent M4-M8 mission explicitly authorizes sequential local engineering
and commits; no mandatory formal-acceptance label is inferred. Publication is
explicitly excluded. All M1-M8 formal owner acceptances remain pending.
