# RewindDB roadmap

Dependency-aware sequence; only one implementation milestone active at a time.
Acceptance evidence, not code presence, controls milestone state.

| Milestone | Outcome | Depends on | Current state |
|---|---|---|---|
| M1 Foundation | Standalone repository, build, tests, CI plan, documents | Requirements/design/plan | Verified locally; owner acceptance pending |
| M2 In-memory core | PUT/GET/DELETE/EXISTS, validation, revisions | M1 verified | Verified locally; owner acceptance pending |
| M3 Historical versioning | Immutable events, tombstones, GET AT, HISTORY | M2 verified checkpoint + explicit M3 continuation authorization | Verified locally; owner acceptance pending |
| M4 Storage representation | Codec and file validation with golden fixtures | M3 | Planned |
| M5 WAL | Native append/sync, process ownership, durable API | M4 | Planned |
| M6 Crash recovery | Replay, strict corruption policy, explicit tail repair | M5 | Planned |
| M7 Snapshots | Validated history-preserving checkpoints | M6 | Planned |
| M8 Index evaluation | Profile lookup/replay; optimize only measured costs | M7 | Planned |
| M9 Concurrency | Shared reads, serialized mutations, race tests | M8 | Planned |
| M10 Maintenance | Compaction and explicit retention | M9 | Planned |
| M11 CLI | Interactive documented commands and encoded binary input | M10 | Planned |
| M12 Benchmarks | Bounded measured performance/resource report | M11 | Planned |
| M13 CI hardening | Sanitizers/static analysis/platform matrix | M12 | Planned |
| M14 Portfolio | Verified examples, architecture and measured claims | M13 | Planned |
| M15 Release | Reproducibility, acceptance review and versioned delivery | M14 | Planned |

CI starts in M1; M13 expands it rather than waiting to automate tests. M4 defines
encoding without claiming restart durability; the first persistent public engine
waits until WAL/recovery are certified. Full milestone details are in the
[master plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md).
