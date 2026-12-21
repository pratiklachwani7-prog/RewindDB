# Continuation checkpoint

Read [status](PROJECT_STATUS.md), [plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md)
and [verification](docs/verification/INITIAL_CORE.md) before continuing.

Initial mission authorizes M1-M2 and local verification. Additional user instruction
authorizes a new GitHub repository and commit push. Use the supplied existing
folder; do not modify sibling projects. No user data or existing work was present.

Design: C++20, owned current-value hash map first, global uint64 revisions,
single-thread confinement. History starts at M3; WAL/recovery at M4-M6. No database
dependency, containers, package downloads or benchmark claims.

Current work: M1 and M2 implemented and locally verified, not owner-accepted.
Nine public API behaviors pass in Debug and Release; examples run in both builds.
No history/disk/concurrent API exists. Serial builds, bounded 1 MiB fixtures.

Resume commands are in README. Publication is blocked: GraphQL createRepository
and REST POST /user/repos both denied the current CLI token. Browser fallback
cannot bind minimized browser windows and the browser host is unavailable.
No remote was added and no source was pushed. The user has been asked to create
an empty private `pratiklachwani7-prog/RewindDB` or refresh CLI authentication.
Inspect remote state before adding origin/pushing; do not generate conflicting
README/license commits remotely. Verify remote main SHA and all four hosted jobs.

Detailed phase-by-phase report: [initial delivery](docs/verification/INITIAL_DELIVERY.md).
After checkpoint review, the next three implementation tasks are:

1. Add failing M3 tests for GET AT 0/between-events/head/future and typed revision
   errors using the event table in A07; finalize the new public result types.
2. Replace latest-only entries with per-key immutable event chains and implement
   binary-search historical reads while preserving all M2 behavior.
3. Add deletion tombstones, ascending HISTORY, reinsertion and history-copy tests;
   verify M3 and update learning/status before considering persistence.

Known verification limits: overflow guard reviewed, not exhausted at runtime;
allocation-failure injection and sanitizers deferred. No benchmark claims.
