# Experimental candidate acceptance matrix

| Gate | Required evidence | Current status |
|---|---|---|
| M1-M13 requirements review | Per-milestone requirements/evidence/limits | [Review](../verification/OWNER_ACCEPTANCE_REVIEW.md); owner decision Pending |
| M14 checkpoint | All examples/snippets/replays, exact-SHA platform/sanitizer checks | Verified `3d1727d`, six jobs; owner acceptance Pending |
| Candidate authority | Conditional explicit M15 authorization and M14 gate review | Recorded; engineering permitted |
| Version/format scope | Candidate label, compatibility policy, no silent format change | Implemented; [policy](VERSION_POLICY.md); owner acceptance Pending |
| Clean local builds | Unused Debug/Release directories, strict serial builds | Both passed; 28/28 CTest each |
| Installation and removal | Isolated space-containing prefix, consumer, relocation, sentinel-preserving removal | Both clean configurations passed; installed and ZIP consumers |
| CLI/persistence/recovery/concurrency | Full CTest and installed/packaged smoke | Both local configurations passed; original cases retained |
| Windows/Linux candidate checks | Exact-SHA normal platform jobs and sanitizers, disclose TSan deferral | ce0f95a, run 51151916771: all six passed; TSan actually executed |
| N08 allocation failure | Propagation with unchanged logical state under controlled allocation failures | Code review only; injection not performed; remains open under unchanged SRS |
| Other qualification limits | Physical/scale/security/analyzer scope decisions | [Known limits](KNOWN_LIMITATIONS.md); owner scope decision Pending |
| Learning/docs | <=600 lines, valid local links, preserved learning status | 25 Not Started topics; final check recorded in candidate report |
| Engineering acceptance | Requirement gates/N08 disposition and explicit owner decisions | Blocked; [one M1-M15 decision](OWNER_DECISION.md); 0 accepted |
| License | Separate owner choice before intended licensed distribution | Pending; none selected; unreleased engineering acceptance need not select one |
| Public release | Explicit Release/tag/binary upload decision after required release gates | Not authorized; no publication performed |

This matrix distinguishes engineering verification from owner acceptance. A known
qualification gap is not a passed requirement. [Final recommendation](FINAL_REPORT.md).

Implementation evidence: [ce0f95a / run 51151916771](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51151916771).
Four normal jobs each passed full 28/28 and installed/extracted-package checks;
ASan/UBSan full 28/28; TSan supported=true and concurrency 1/1. No mandatory
candidate installation/build/regression failure remains; unresolved requirements
and owner gates are not converted to passes by CI success.
