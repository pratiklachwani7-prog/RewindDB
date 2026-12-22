# Project status

As of 2026-12-22. Independent C++20 project in the supplied existing folder.

| Dimension | State |
|---|---|
| Requirements | Baseline complete for initial scope and later feature contracts |
| Feasibility | Tools/resources inspected; real C++20 Debug and Release builds passed |
| Architecture | Transparent hash/version-chain index, native WAL ownership/sync, strict replay, evidence-preserving repair, full-history checkpoints |
| Planning | All 15 milestones specified; explicit continuation authorizes sequential local M4-M8 |
| Implementation | M1-M8 implemented and locally verified; M9 unstarted |
| Verification | Debug 21/21 and Release 21/21; memory/persistent examples passed; process-kill/fault tests and raw bounded benchmarks recorded |
| Formal acceptance | No milestone accepted by owner yet |
| Publication | Blocked: GitHub token denied repository creation through GraphQL and REST; nothing pushed |

The persistent engine preserves historical values and tombstones across reopen,
native WAL synchronization, controlled process crashes, explicit tail repair and
snapshot/suffix replay. It remains thread confined. No compaction, retention,
command interpreter, production/power-loss certification or hosted CI result.

Next: owner acceptance checkpoint for M1-M8, then a separately authorized M9
concurrency design. See the [M4-M8 report](docs/verification/M4_M8_DELIVERY.md).
Publication is excluded from this mission; previous credential failure was not retried.
