# Test strategy

Initial seam: public `Database` methods authorized by the mission. The first test
runner uses exceptions rather than C assert, so Release/NDEBUG retains checks.
CTest invokes one named behavior at a time; unknown names must exit nonzero.

Use one behavior at a time: add failing test, build/run and record actual failure,
implement minimal behavior, rerun focused case, then the affected regression suite.
Refactor only with a green suite and rerun afterward. No mocks of map internals.

M2 covers A01-A06 plus the build/example A13. Exact limit fixtures are at most
1 MiB; no benchmarks, threads, timers or network dependencies. Expected results
are literal examples from requirements. Verify Debug and Release independently.
Review overflow and allocation ordering; do not pretend bounded tests exhaust
uint64 or prove behavior under every allocator failure.

M3 now adds nine cases for immutable PUT histories, boundary lookups, tombstones,
validation, binary/empty data, owned copies, bounded history growth, multi-key
historical state and exact input limits. The original nine M2 cases remain intact.
Three separately observed RED/GREEN implementation slices are recorded in the
[M3 report](../verification/M3_VERSIONING.md). Supplemental cases cover invariants
of those slices; they are regression checks rather than invented RED runs.

Later milestones add tests alongside their implementation: M4 golden codec
fixtures and invalid input; M5 native file/sync adapters; M6 crash
processes and repeat recovery; M7 publication boundaries; M9 interleavings/race
detector; M10 differential retention; M11 CLI transcripts; M12 optional benchmarks.

CI starts with Windows and Linux configure/build/CTest/example. CI results must be
checked on the pushed commit; workflow existence alone is not platform evidence.
No production or unrelated database fixtures are used.
