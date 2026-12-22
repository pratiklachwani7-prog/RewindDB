# Master implementation plan

Current extension: explicit M14 and conditional M15 experimental candidate authority
is recorded in the [final-phase plan](FINAL_PHASE_PLAN.md). M14 is verified on
`3d1727d`; [M15 entry/design](M15_ENGINEERING.md) distinguishes candidate work from
unresolved formal acceptance/release/licensing gates. Earlier authority below is
historical; no formal acceptance or release publication is inferred.

M9-M13 continuation is explicitly authorized, including verified normal pushes.
The user explicitly approved PUBLIC visibility. Reviewed sequential execution:
[M9-M13 plan](M9_M13_EXECUTION.md); [current evidence](../verification/M9_M13_DELIVERY.md).
No prior formal acceptance is fabricated; M14/M15 are outside this authorization.

2026-12-22 M4-M8 continuation: all five milestones are explicitly authorized
locally, sequentially. Reviewed execution/refinements are in
[M4-M8 plan](M4_M8_EXECUTION.md); actual evidence is in the
[consolidated report](../verification/M4_M8_DELIVERY.md). Formal acceptance stays
pending for M1-M8. M4 now includes explicit non-durable save/load, followed by
M5 native live-WAL ownership/sync. Publication is excluded from this mission.

Baseline 2026-12-21. Initial authorization covers M1-M2, then a review checkpoint.
Requirements, feasibility and architecture precede this plan. Each later milestone
must revisit its assumptions and add a focused implementation plan before code.

2026-12-22 continuation: the user explicitly authorizes local M3 implementation
and requests `using namespace std;` C++ style. M1-M2 remain verified, with formal
owner acceptance pending. This continuation authorizes work, not acceptance.

## M1: project foundation

- Objective/dependency: reproducible lightweight build after the design baseline.
- Components/tasks: independent main repository, CMake library/test/example
  targets, strict warnings, CTest, minimal CI, documentation navigation.
- Code changes: CMakeLists, public header, initial source, harness and example.
- Tests: configure/build, behavioral missing-key smoke, unknown test rejection.
- Acceptance: fresh configure/build/CTest/example succeeds; no fetched dependency.
- Risks: environment/toolchain drift; serial build and observed version evidence.
- Documents: README, AGENTS, status, handover and verification record.
- Learning: CMake target ownership, CTest, SDLC and public testing seams.

## M2: in-memory key-value core

- Objective/dependency: correct current-value API after M1 verification.
- Components/tasks: owned entries, PUT/GET, revisions, validation, DELETE/EXISTS;
  implement each behavior with RED then GREEN before the next slice.
- Code changes: database header/source, public API tests, runnable example.
- Tests: missing keys, updates, cross-key revisions, binary bytes, empty values,
  deletion/reinsertion, boundary lengths, ownership, independent instances.
- Acceptance: A01-A06/A13 pass with strict warnings and bounded deterministic tests.
- Risks: allocation failure and counter ordering; publish candidate then advance.
- Documents: API, verification, status, handover, learning topics.
- Learning: ownership/RAII, hash maps, optional, exception safety and TDD.

## M3: historical versioning

- Objective/dependency: immutable history after M2 checkpoint review.
- Components/tasks: per-key vectors, tombstones, get_at/history, revision checking.
- Code changes: internal representation and new owned API result types/tests.
- Tests: A07 table, before-first/between-event/latest/future revisions, reinsertion.
- Acceptance: latest behavior preserved and every A07 answer/history matches.
- Risks: conflating empty values and tombstones; use explicit event kind.
- Documents: versioning/API updates and evidence; learning binary search/tombstones.

### M3 reviewed execution slices (2026-12-22)

Reuse this plan and the existing Database test seam; no parallel milestone work.
M2's nine Debug tests and runnable example pass at the restored checkpoint.

1. Add owned `Version` records (`revision`, `VersionKind`, binary `value`) and
   `history(key)`. Prove a failing single/multiple/repeated-PUT history case;
   replace latest-only entries with `unordered_map<string, vector<Version>>`.
2. Add `get_at(key, revision)` and `invalid_revision`. Prove a failing historical
   lookup case; implement `upper_bound`, zero/before-first absence and rejection
   of revisions above the global head, including for missing keys.
3. Prove a failing deletion-history case; append tombstones instead of destroying
   chains, preserve missing-delete no-op and recreation ordering. Verify A07.
4. Add bounded regression coverage for binary/empty data, input boundaries,
   immutability of returned copies, repeated updates, multi-key global ordering,
   validation/no-mutation, and snapshot-like historical boundaries across keys.
5. Review/refactor, demonstrate historical reads in the existing example, verify
   serial Debug and Release builds/tests/examples, check documentation and diff,
   update learning notes and prepare owner acceptance evidence. Commit locally.

Publication is still blocked and will not be retried in M3. No persistence, WAL,
snapshot objects, recovery, compaction or thread-safety work is included.

Validation order for GET AT: validate key, validate requested revision, then find
history. `VersionKind::put` carries a value (possibly empty); `tombstone` has an
empty value and signifies absence. History returns independent mutable copies;
stored events themselves are never rewritten. Public types are serializable as
explicit fields later; their native layout is not a file format.

Exception safety: construct each candidate before appending, advance revision
only after success. For a new key, construct a nonempty chain before map insertion
so allocation failure cannot leave an empty indexed key. vector reallocation uses
nonthrowing moves of owned standard strings. Total retained history remains
unbounded by record count; per-input limits do not silently become retention.

## M4: persistent storage format

- Objective/dependency: validate v1 codec after M3 semantics stabilize.
- Components/tasks: byte encoding, bounded decoder, checksums, temp-file fixtures.
- Code changes: codec/storage modules and golden binary fixtures encoded by tests.
- Tests: endian literals, all truncation offsets, invalid sizes/opcodes/checksums.
- Acceptance: round-trip retains every event; malformed input rejected before use.
- Risks: integer overflow/unbounded allocation; checked sums and documented limits.
- Documents: freeze storage ADR with evidence; learning serialization/file I/O.

## M5: write-ahead log

- Objective/dependency: durable mutation path after codec qualification.
- Components/tasks: native file RAII, append loop, sync errors, exclusive ownership,
  persistent open lifecycle; preallocate publication memory before append.
- Code changes: platform I/O adapters, WAL and lifecycle API.
- Tests: short writes/sync failures, two-process ownership, controlled reopen.
- Acceptance: valid acknowledged records sync before visibility; failures poison
  handle pending recovery. No stream-flush durability claim.
- Risks: OS/filesystem differences; document supported paths and limitations.
- Documents: WAL/API/platform contract; learning file handles and sync ordering.

## M6: crash recovery

- Objective/dependency: certify replay and tail/corruption policy after M5.
- Components/tasks: candidate reconstruction, strict open, explicit repair mode.
- Code changes: recovery coordinator, fault-injection adapters and process harness.
- Tests: A08-A09, byte-boundary interruptions, process kill, repeat recovery.
- Acceptance: no skipped corrupted frame; idempotent valid-prefix reconstruction.
- Risks: repairing user bytes prematurely; preserve evidence and require repair mode.
- Documents: recovery report/support matrix; learning crash consistency.

## M7: snapshots

- Objective/dependency: bounded replay startup after recovery qualification.
- Components/tasks: snapshot codec, manifest/generation ADR, validated temporary
  write, native publication, WAL suffix reconciliation and cleanup ordering.
- Code changes: snapshot manager, recovery integration and publication fixtures.
- Tests: A10, all publication failure boundaries and damaged/orphan snapshots.
- Acceptance: all retained historical answers match before/after snapshot.
- Risks: deleting only valid copy; retire files only after durable publication.
- Documents: snapshot ADR and recovery evidence; learning checkpoints/atomic rename.

## M8: indexing and query evaluation

- Objective/dependency: measure index costs on the recovered M7 engine.
- Components/tasks: bounded profiling fixtures, compare current map/vector design.
- Code changes: benchmark scaffolding; index changes only if measurements justify.
- Tests: differential query equivalence plus baseline timing/resource reporting.
- Acceptance: publish workload and results; any optimization preserves all answers.
- Risks: premature trees or misleading averages; include key/value sizes and spread.
- Documents: index decision/report; learning complexity versus observed cost.

## M9: concurrency

- Objective/dependency: linearizable same-process access after M8 baseline.
- Components/tasks: one shared mutex, one lock acquisition per operation, serialized
  revision/WAL/publication, snapshot coordination.
- Code changes: locking in API and concurrency tests.
- Tests: A11, bounded interleavings, unique revisions, supported race detection.
- Acceptance: no observed races/deadlocks, histories satisfy serialized contract.
- Risks: nested locks/starvation; documented lock discipline and explicit limits.
- Documents: concurrency contract/results; learning mutexes and linearizability.

## M10: maintenance and retention

- Objective/dependency: safe growth control after M9 synchronization.
- Components/tasks: full-history compaction first; explicit retention floor later.
- Code changes: maintenance manager, atomic file publication integration.
- Tests: A12, differential history queries and interrupted compaction.
- Acceptance: retained answers unchanged; expired answers typed explicitly.
- Risks: accidental history loss; never infer retention from storage pressure.
- Documents: maintenance policy/evidence; learning compaction and reachability.

## M11: CLI and developer experience

- Objective/dependency: usable local command interface after stable engine M10.
- Components/tasks: parser, lifecycle/errors, GET key AT revision, HISTORY, encoding.
- Code changes: CLI executable separated from library.
- Tests: transcripts, malformed input, exit codes and quoted/binary inputs.
- Acceptance: reproducible sessions use the same engine API and preserve semantics.
- Risks: ambiguous grammar/terminal data; explicit encoding and bounded parsing.
- Documents: command reference/examples; learning adapters and error UX.

## M12: performance and resources

- Objective/dependency: measured engineering trade-offs on usable M11 engine.
- Components/tasks: seeded bounded workloads, read/write/recovery distributions,
  memory and storage measurements with machine/config context.
- Code changes: optional benchmark target; never part of quick unit tests.
- Tests: correctness checks around each workload; no fragile timing assertions.
- Acceptance: reproducible measurements and limitations, no invented targets.
- Risks: RAM scarcity/cache bias; cap fixture sizes and describe warm/cold runs.
- Documents: benchmark report; learning measurement and percentile interpretation.

## M13: automated quality hardening

- Objective/dependency: release-grade automation after M12 workload knowledge.
- Components/tasks: expand M1 CI to sanitizers/static analysis/compiler matrix.
- Code changes: CI/tool configuration and fixes justified by findings.
- Tests: full unit/integration/recovery suites on supported environments.
- Acceptance: mandatory hosted jobs green on exact candidate commit; report skips.
- Risks: unsupported sanitizer on MinGW; use supported Linux configurations.
- Documents: contributor/test instructions; learning CI and static analysis limits.

## M14: portfolio documentation

- Objective/dependency: accurate presentation after M13 evidence exists.
- Components/tasks: README examples, diagrams, recorded terminal sessions and links.
- Code changes: documentation/example refinements, no speculative feature work.
- Tests: run every example; audit links, claims and 600-line document lengths.
- Acceptance: every feature/performance claim has linked evidence.
- Risks: implying production readiness; state trust/durability limits plainly.
- Documents: portfolio guide/technical report; learning technical communication.

## M15: engineering release

- Objective/dependency: review reproducible candidate after all prior gates.
- Components/tasks: full requirement review, version policy, packaging, release notes.
- Code changes: version/package metadata and fixes from release verification.
- Tests: clean builds, install/uninstall in owned temp path, end-to-end acceptance.
- Acceptance: reviewed evidence, no unmet required gate, explicit release decision.
- Risks: publishing unverified artifacts; publication only within current authority.
- Documents: final report/support limits; learning release engineering.

## Tracking rules

`PROJECT_STATUS.md` is authoritative for actual state. ROADMAP is navigation and
sequence. States: Planned -> In Progress -> Implemented -> Verified -> Accepted;
Blocked may annotate any incomplete state. Maintainer verification is distinct
from owner acceptance. Never report a milestone accepted without that review.
