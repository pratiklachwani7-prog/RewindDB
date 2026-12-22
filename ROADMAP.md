# RewindDB roadmap

M14 and conditional M15 candidate engineering are explicitly authorized.
Formal acceptance stays pending. [Approved plan](docs/plans/FINAL_PHASE_PLAN.md).

Dependency-aware sequence; only one implementation milestone active at a time.
Acceptance evidence, not code presence, controls milestone state.

| Milestone | Outcome | Depends on | Current state |
|---|---|---|---|
| M1 Foundation | Standalone repository, build, tests, CI plan, documents | Requirements/design/plan | Verified locally; owner acceptance pending |
| M2 In-memory core | PUT/GET/DELETE/EXISTS, validation, revisions | M1 verified | Verified locally; owner acceptance pending |
| M3 Historical versioning | Immutable events, tombstones, GET AT, HISTORY | M2 verified checkpoint + explicit M3 continuation authorization | Verified locally; owner acceptance pending |
| M4 Storage representation | Codec, strict validation, history save/load | M3 + explicit continuation | Verified locally; owner acceptance pending |
| M5 WAL | Native append/sync, process ownership, persistent API | M4 verified | Verified locally; owner acceptance pending |
| M6 Crash recovery | Replay, strict corruption policy, explicit tail repair | M5 verified | Verified locally; owner acceptance pending |
| M7 Snapshots | Validated history-preserving checkpoints, full WAL retained | M6 verified | Verified locally; owner acceptance pending |
| M8 Index evaluation | Bounded baseline/candidate measurement, transparent hash lookup | M7 verified | Verified locally; owner acceptance pending |
| M9 Concurrency | Shared reads, serialized mutations, race tests | M8 | Verified locally; owner acceptance pending |
| M10 Maintenance | Full-history redundant-checkpoint reclamation; retention deferred | M9 | Verified locally; owner scope/acceptance pending |
| M11 CLI | Interactive documented commands and encoded binary input | M10 | Verified locally; owner acceptance pending |
| M12 Benchmarks | Bounded measured performance/resource report | M11 | Verified locally; owner acceptance pending |
| M13 CI hardening | Sanitizers/static analysis/platform matrix | M12 | Verified locally; owner acceptance pending |
| M14 Portfolio | Verified examples, architecture and measured claims | M13 | Locally verified; hosted status in PROJECT_STATUS; owner acceptance pending |
| M15 Release | Candidate build/install/package checks; final owner release gates | M14 | Local candidate checks passed; hosted pending; final release gate blocked |

CI starts in M1; M13 expands it rather than waiting to automate tests. M4 exports
explicit history; M5-M7 add native-synced writes and tested recovery/checkpoints.
Power-loss and cross-platform certification remain open. Full milestone details are in the
[master plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md).
