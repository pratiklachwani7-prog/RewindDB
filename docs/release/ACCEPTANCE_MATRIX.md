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
| Windows/Linux candidate checks | Exact-SHA normal platform jobs and sanitizers, disclose TSan deferral | Hosted candidate qualification pending |
| Failure/certification limits | N08 gaps, physical/scale/security/analyzer scope decisions | [Known limits](KNOWN_LIMITATIONS.md); owner decision Pending |
| Learning/docs | <=600 lines, valid local links, preserved learning status | 25 Not Started topics; final check recorded in candidate report |
| Release acceptance | All required gates resolved by owner | Blocked; no acceptance inferred |
| License | Owner selects terms separately | Pending; no license selected |
| Publication | Explicit separate Release/tag/binary upload authorization | Not authorized; no publication performed |

This matrix distinguishes engineering verification from owner acceptance. A known
qualification gap is not a passed requirement. [Final recommendation](FINAL_REPORT.md).
