# Milestone acceptance matrix

| Gate | Required evidence | Requirements | Decision |
|---|---|---|---|
| Foundation/design baseline | SRS, feasibility observations, ADRs, design and complete plan reviewed against mission | N07-N11 | Established |
| M1 | Clean CMake build, runner negative check, CTest, runnable example, CI configuration | A13 | Locally verified; owner acceptance pending |
| M2 | RED/GREEN record; A01-A06 pass; strict-warning Debug/Release; review and handover | F01-F06, N01,N05,N08 | Locally verified; owner acceptance pending |
| M3 | Version/tombstone A07 cases plus M2 regression | F07 | Implemented and verified locally; owner acceptance pending |
| M4 | Golden encoding/decoding and hostile-length/format tests | F08-F09,N10 | Planned |
| M5 | Real append/sync/ownership tests and documented error lifecycle | F09,N02 | Planned |
| M6 | A08-A09, kill tests, idempotence and corruption report | F08-F10,N03 | Planned |
| M7 | A10 and snapshot publication failure tests | F11 | Planned |
| M8 | Reproducible bounded index comparison with query equivalence | N04 | Planned |
| M9 | A11, linearization evidence, supported race detector | F12 | Planned |
| M10 | A12 and interrupted compaction preservation | F13,N06 | Planned |
| M11 | CLI transcript suite and command documentation | F14 | Planned |
| M12 | Actual latency/memory/storage/recovery measurements | N04-N06 | Planned |
| M13 | Required hosted checks green for release candidate | N07,N11 | Planned |
| M14 | Examples/claims/link/length review | N09 | Planned |
| M15 | All required gates, clean reproducibility, explicit release review | All | Planned |

Passing tests establish verification of the implemented scope, not acceptance of
future work. Initial owner acceptance remains pending the delivered checkpoint.
