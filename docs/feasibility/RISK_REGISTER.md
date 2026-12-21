# Risk register

| Risk | Impact | Mitigation / exit evidence | Owner/checkpoint |
|---|---|---|---|
| Limited RAM | Build stalls | One compiler job; bounded fixtures; measure before expensive work | Maintainer / every build expansion |
| 32-bit compiler | Address-space ceiling | Keep fixtures small; disclose; evaluate x64 before scale tests | Maintainer / M12 |
| Misstated durability | Lost acknowledged writes | No persistence claims before native sync plus crash evidence | Maintainer / M4-M6 |
| Corrupted lengths | Excess allocation or invalid parsing | Validate version, lengths, sums and checksum before allocation/application | Maintainer / M4 |
| Scope expansion | No working core | Finish M1, then M2; defer history/storage | Maintainer / every milestone |
| Revision overflow | Ordering breaks | Check uint64 maximum before mutation | Maintainer / M2 |
| Partial allocation failure | Broken state/revision | Construct owned data before publish; update counter last | Maintainer / M2 |
| Mutable history lost by compaction | Wrong past reads | Full history default, explicit retention, differential query tests | Maintainer / M10 |
| OneDrive filesystem behavior | File publication surprises | Native storage qualification on supported local filesystem; never infer sync guarantees | Maintainer / M4-M7 |
| Custom test runner misses failures | False success | Exceptions, nonzero exit and demonstrated RED; use richer framework when needed | Maintainer / M1-M2 |
| Public disclosure | Unintended exposure | Initial hosted repo private; review tracked files before commit | Maintainer / delivery |
| Concurrent access before M9 | Data races | Explicit single-thread contract, no thread-safety claim | Maintainer / M2-M8 |
