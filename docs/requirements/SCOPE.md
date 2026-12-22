# Scope

## Current final-mission review

M1-M13 are implemented and verified; the dated sections below record historical
authority. The final mission authorizes consolidated review and verified source
publication. [Owner scope decisions](../verification/OWNER_ACCEPTANCE_REVIEW.md)
remain pending. [M14 and conditional M15 candidate work](../plans/FINAL_PHASE_PLAN.md)
are now explicitly authorized. PUBLIC source publication was explicitly approved;
no GitHub Release, tag, binary upload or license choice is authorized.

## This execution

- Complete requirements, feasibility, architecture and dependency-aware planning.
- M1: standalone repository, C++20/CMake, lightweight tests, CI configuration.
- M2: in-memory PUT, GET, DELETE, EXISTS, revisions, validation, runnable example.
- Focused tests, review, learning notes, handover and authorized GitHub publication.

## Planned later

M3 immutable history; M4 storage encoding; M5 WAL; M6 recovery; M7 snapshots;
M8 measured indexing improvements; M9 concurrency; M10 compaction; M11 CLI;
M12 benchmarking; M13 CI hardening; M14 portfolio; M15 engineering release.

## Excluded

SQL, distributed replication, transactions across keys, a web application,
production financial use, authentication services, encryption at rest, embedded
third-party database engines, mandatory containers and unmeasured performance
claims. No changes to other projects. No advanced milestones in this checkpoint.

Use the supplied existing `Project 10 RewindDB` directory; no new project number
is assigned. Repository name: `RewindDB`; initial visibility: private.

## Authorized continuation: 2026-12-22

M3 adds immutable in-memory version chains, GET AT, HISTORY and tombstones while
preserving M2 semantics and limits. Verify Debug/Release, update the example,
learning notes and owner acceptance report; commit locally. Formal acceptance
stays pending. No disk, WAL, recovery, snapshots, compaction or concurrency work.
The user also requests `using namespace std;` style throughout the C++ code.

## Authorized M4-M8 continuation

Sequential local export/import, WAL/native sync, recovery/fault tests, snapshots
and measured indexing are implemented. Publication is explicitly excluded. Formal
owner acceptance remains pending. M9 onward needs its own authorization. Full WAL
is retained; no compaction/retention or thread-safe access is introduced. Evidence:
[consolidated report](../verification/M4_M8_DELIVERY.md).
