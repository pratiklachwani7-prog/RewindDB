# Milestone acceptance matrix

| Gate | Required evidence | Requirements | Decision |
|---|---|---|---|
| Foundation/design baseline | SRS, feasibility observations, ADRs, design and complete plan reviewed against mission | N07-N11 | Established |
| M1 | Clean CMake build, runner negative check, CTest, runnable example, CI configuration | A13 | Locally verified; owner acceptance pending |
| M2 | RED/GREEN record; A01-A06 pass; strict-warning Debug/Release; review and handover | F01-F06, N01,N05,N08 | Locally verified; owner acceptance pending |
| M3 | Version/tombstone A07 cases plus M2 regression | F07 | Implemented and verified locally; owner acceptance pending |
| M4 | Golden codec, malformed/truncated data, binary history save/load | F08-F09,N10 | Verified locally; owner acceptance pending |
| M5 | Native sync, short writes, writer exclusion, failed-handle/reopen lifecycle | F09,N02 | Verified locally; owner acceptance pending |
| M6 | A08-A09, every tail offset, evidence-preserving repair, process kills | F08-F10,N03 | Verified locally; owner acceptance pending |
| M7 | A10, snapshot/WAL conflicts, truncation, publication fault/kills | F11 | Verified locally; owner acceptance pending |
| M8 | Raw baseline/candidate trials and linear-model historical equivalence after rebuild | N04 | Verified locally; owner acceptance pending |
| M9 | A11, linearization evidence, supported race detector | F12 | Verified; owner acceptance pending |
| M10 | A12 and interrupted maintenance preservation; redundant snapshot reclamation only | F13,N06 | Verified bounded scope; owner scope/acceptance pending |
| M11 | CLI transcript suite and command documentation | F14 | Verified; owner acceptance pending |
| M12 | Actual latency/memory/storage/recovery measurements | N04-N06 | Verified bounded measurements; owner acceptance pending |
| M13 | Six hosted checks green on exact published source SHA; candidate engineering separately tracked at M15 | N07,N11 | Verified; owner acceptance pending |
| M14 | Compiled snippet, real CLI replay, claims/link/length review; six exact-SHA jobs | N09 | Verified; owner acceptance pending |
| M15 | Clean candidate build/install/consumer/ZIP/removal, owner release gates | All | Local/hosted candidate checks passed on ce0f95a; N08/owner closure gates unresolved |

Passing tests establish verification of the implemented scope, not acceptance of
future work. Initial owner acceptance remains pending the delivered checkpoint.

See the [consolidated M1-M13 owner review](../verification/OWNER_ACCEPTANCE_REVIEW.md)
for per-milestone evidence, unperformed checks and decisions. M14/M15 follow the
[recorded final-phase authority and checkpoint](FINAL_PHASE_PLAN.md); final release
acceptance is tracked in the [candidate matrix](../release/ACCEPTANCE_MATRIX.md).
