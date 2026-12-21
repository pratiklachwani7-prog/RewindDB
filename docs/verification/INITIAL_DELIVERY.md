# Initial engineering delivery report

Date: 2026-12-21. Initial authorized implementation scope: M1-M2.
Publication is authorized but currently blocked by GitHub credential permissions.

## SDLC phases

| Mission phase | Status and deliverables | Remaining work |
|---|---|---|
| 1 Requirements | Complete baseline: SRS, scope, user stories, acceptance criteria | Refine before each future milestone |
| 2 Feasibility | Complete: actual tool/resource inspection, stack, risks, ADR 001 | Recheck environment before heavier work |
| 3 Architecture | Initial design complete: API, data structures, revisions, storage/WAL/recovery proposals, Mermaid flows, ADR 002 | Qualify persistent formats and platform behavior during M4-M7 |
| 4 Planning | Complete 15-milestone roadmap, master plan, test strategy, acceptance matrix | Focused design/test plan at each later milestone |
| 5 Implementation | M1-M2 implemented: standalone CMake library, tests, example, bounded in-memory API | M3-M15 |
| 6 Verification | Debug 9/9 and Release 9/9 passed; examples and document checks passed | Hosted CI and future feature qualification |
| 7 Delivery planning | Reproducible local build instructions and Windows/Linux CI configured | Hosted execution, installation/releases later |
| 8 Documentation | Navigation, AGENTS, status, handover, security and evidence maintained | Continue after every coherent batch |
| 9 Learning | Eight interview topics, each with required fields and Not Started status | User-confirmed learning progress and future topics |
| 10 Portfolio | Honest introduction, architecture, working example and limits | Durable/history demos and measured benchmarks later |
| 11 Tracking | Implemented, verified and owner-accepted states separated | Owner checkpoint review; future milestone evidence |
| 12 Autonomous execution | Authorized local foundation/core completed without expanding into advanced features | External publication blocked by token permissions |
| 13 Git safety | Independent main repository; conventional local commits; reviewed files, no destructive operations | Remote creation/push after access is available |
| 14 Final report | This report and precise continuation handover | Refresh publication evidence when unblocked |

## Selected architecture and trade-offs

C++20, CMake, Ninja locally, standard-library containers, CTest without downloaded
test dependencies. Current map owns binary keys and latest `Entry` values. Global
uint64 revisions advance only on successful mutations; owned reads decouple caller
lifetime from storage. Single-thread confinement avoids premature locking.

Expected map operation cost is O(1) on average in entry count, with hashing/copying
cost proportional to byte lengths and O(K) worst-case lookup. Owned reads cost a
copy but avoid dangling results. No sorted scan is promised. Proposed durable
architecture uses an append-only WAL, strict replay and later history-preserving
snapshots. It is documented, not implemented or compatibility-certified.

## Roadmap and implementation

15 milestones in total. M1 and M2 are implemented and locally verified; none has
formal owner acceptance yet. M3 historical versioning is next; M4-M15 are planned.
No simultaneous implementation of later milestones occurred.

Source deliverables:

- `include/rewinddb/database.hpp`: public owned types, errors, limits and API.
- `src/database.cpp`: PUT, GET, DELETE (`erase`), EXISTS, validation, global head.
- `tests/database_tests.cpp`: nine independently registered public behaviors.
- `examples/basic.cpp`: executable checked store/update/read/delete session.
- `CMakeLists.txt`: C++20 targets, strict warnings, CTest.
- `.github/workflows/ci.yml`: Windows/Linux x Debug/Release build/test/example/doc checks.
- `scripts/check_docs.py`: local file-link and document-length checks.

Docs include all requested requirements, feasibility, architecture and planning
paths, plus README, AGENTS, ROADMAP, PROJECT_STATUS, HANDOVER, toLearn, security,
ADRs and verification. At this delivery there are 28 Markdown files, each under
600 lines. All local file targets resolve; anchors/external URLs are not checked.

## Verification and review

See [exact evidence](INITIAL_CORE.md) for commands and RED/GREEN observations.
Both configurations build with `-Wall -Wextra -Wpedantic -Werror`. Nine tests pass
per configuration (18 local CTest case executions); no final test fails. The
negative test-runner invocation deliberately failed, as did recorded RED stages.
Both examples exit zero and show PUT revisions 1/2, GET `light @ 2`, DELETE 3,
then absence. No benchmark measurements are presented.

Review checked counter publication, validation at every key-taking entry point,
owned results, missing-delete no-op and candidate-before-replacement allocation.
Revision overflow has a guard reviewed directly; no practical uint64-exhaustion
or allocator-failure injection test was run. No independent reviewer was used.
Sanitizers, persistence, crash recovery, history and concurrency qualification
remain deferred to their planned milestones. Local compiler is 32-bit MinGW.

## Git and publication

- Local repository uses `main` and has no unrelated user changes.
- Foundation commit: `3b22f30` (`chore: establish RewindDB engineering and build foundation`).
- Core commit: `2d34000` (`feat: implement tested in-memory key-value core`).
- Delivery documentation is a subsequent conventional commit; use `git log -1`
  for its exact ID rather than embedding a self-referential commit hash here.
- GitHub account verified: `pratiklachwani7-prog`.
- Desired repository: private `pratiklachwani7-prog/RewindDB`.
- `gh repo create` failed: `Resource not accessible by personal access token (createRepository)`.
- Explicit REST `POST /user/repos` also failed with HTTP 403 for that token.
- No repository creation or push succeeded; no hosted CI result exists yet.
- Browser automation fallback was unavailable; no authentication settings changed.

The user can create an empty private repository with that name (no generated
files), or refresh CLI authentication locally with repository creation/write
capability. Do not paste credentials into chat. Once available: inspect the new
remote, add origin, push `main`, compare local/remote SHA and inspect hosted jobs.

## Next three implementation tasks

After the M2 checkpoint review:

1. Add M3 failing GET AT tests from A07 and finalize typed invalid-revision errors.
2. Implement immutable per-key version chains and historical binary search while
   preserving all M2 latest-value behavior.
3. Add tombstones and ascending HISTORY, reinsertion/owned-history tests, then
   verify/update docs before starting persistent storage.

No additional approval is needed to publish the already authorized commits;
the present blocker is credential capability. Advanced implementation follows
the next milestone's review boundary rather than this session's initial scope.
