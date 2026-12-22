# Continuation checkpoint

M1-M14 verified; M15 candidate engineering locally verified, final release gate blocked. Hosted status: M14 six jobs passed; M15 exact-SHA hosted qualification pending.

M14 and conditional M15 candidate engineering authorized; all owner acceptance pending. No Release, tag, asset or license approval.

Read [current status](PROJECT_STATUS.md), [latest evidence](docs/verification/M15_CANDIDATE.md),
[owner review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md) and
[approved plan](docs/plans/FINAL_PHASE_PLAN.md).

Next: owner review of M1-M15 recommendations, unresolved scope/certification decisions and separate release/license decision.
Preserve acceptance Pending until an explicit owner response. Use normal pushes;
compare local/remote main and check exact-SHA CI. No automatic storage repair,
history pruning, destructive Git, release publication or license choice.

Historical M9-M13 evidence: [report](docs/verification/M9_M13_DELIVERY.md).
Source checkpoint `0229894` and review checkpoint `97eae55` each passed all six jobs.
The sections below are dated historical evidence, not current authorization.

## Historical M1-M8 checkpoint details

Read [status](PROJECT_STATUS.md), [plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md)
and the [M4-M8 consolidated report](docs/verification/M4_M8_DELIVERY.md)
before continuing. The [initial core record](docs/verification/INITIAL_CORE.md)
and [initial delivery](docs/verification/INITIAL_DELIVERY.md) remain historical evidence.

Initial mission authorizes M1-M2 and local verification. Additional user instruction
authorizes a new GitHub repository and commit push. Use the supplied existing
folder; do not modify sibling projects. No user data or existing work was present.
The 2026-12-22 continuation explicitly authorizes M3 local implementation and
commits. A subsequent explicit M4-M8 mission authorizes those milestones locally,
sequentially, including acceptance preparation; it excludes publication. Formal
owner acceptance of M1-M8 remains pending. M9 is not authorized by that mission.

Design: C++20, hash map of append-only owned version vectors, global uint64 revisions,
single-thread confinement. Native WAL, strict recovery and full-history checkpoints
are implemented. No database dependency, containers or package downloads. Bounded
measurements and raw trials exist in [M8 results](docs/benchmarks/M8_REPORT.md).

Current work: M1-M8 implemented and locally verified, not owner-accepted.
Debug and Release each pass 21 CTest registrations: all original 18 cases plus
storage/recovery/snapshot/index assertions, process-kill harness and persistent
example. Both memory and persistent examples run. Builds remain serial.

API additions: `get_at(key, revision)`, `history(key)`, owned `Version` with
`VersionKind::put/tombstone`, and `ErrorCode::invalid_revision`. Revision zero is
absent; revisions above global head are errors, even for missing keys. Inputs are
validated first. Missing deletes consume no event/revision. Returned data is owned.
User style: `using namespace std;` in all C++ files, scoped inside `rewinddb` in
the public header, with four-space indentation and attached braces.

Persistent API: `PersistentDatabase(path)` exclusively owns its WAL until RAII
destruction. It exposes existing queries/mutations, snapshot(), static inspect()
and explicit repair_tail(path,evidence). Native sync precedes memory publication;
I/O failure poisons all operations until reopen. Unacknowledged complete records
may appear after recovery. Database save/load is a non-durable explicit export API.
Default open never truncates. Repair first preserves/syncs a new evidence copy.
Snapshots keep all history and full WAL; validate exact overlap, replay only suffix.
Snapshot cap is explicitly 64 MiB. Orphan temporary files are preserved/ignored.

Resume commands are in README. Publication is explicitly excluded from the M4-M8
mission. Prior token permission failure was not retried; no remote/push/hosted CI.
Future publication needs its own authorization and live access verification.

Preserve local main history and inspect live state before continuing. Five
milestone commits record M4-M8 plus their evidence; use `git log -5 --oneline`.

After owner checkpoint review and explicit M9 authorization, the next three tasks are:

1. Review shared/exclusive lock boundaries across reads, writes, recovery and
   snapshots, including hook reentrancy restrictions and lock ordering.
2. Add bounded concurrent histories/revision-uniqueness/deadlock tests at the public
   API and select a supported race-detection environment.
3. Implement the simplest synchronization plan, preserving file/state publication
   ordering and all M1-M8 regressions; verify before moving to retention/compaction.

Known verification limits: overflow guard reviewed, not exhausted at runtime;
allocator-failure injection and sanitizers deferred. Native Windows process-kill
tests are not physical power-loss certification; POSIX source has not run locally.
Full-candidate copies make durable writes O(total history). Snapshot opening reads
both files and was slightly slower than WAL-only opening in the bounded measurements.
