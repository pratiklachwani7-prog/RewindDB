# Continuation checkpoint

Read [status](PROJECT_STATUS.md), [plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md)
and [verification](docs/verification/INITIAL_CORE.md) before continuing.

Initial mission authorizes M1-M2 and local verification. Additional user instruction
authorizes a new GitHub repository and commit push. Use the supplied existing
folder; do not modify sibling projects. No user data or existing work was present.

Design: C++20, owned current-value hash map first, global uint64 revisions,
single-thread confinement. History starts at M3; WAL/recovery at M4-M6. No database
dependency, containers, package downloads or benchmark claims.

Current work: M1 scaffolding created; first build verification in progress. M2
will use public API RED/GREEN slices. Serial builds, bounded 1 MiB fixtures.

Resume commands are in README. Final checkpoint must replace this progress note
with exact verified state, known limitations and the next three tasks.
