# Test strategy

M15 runs `scripts/check_install.py <build> --config Debug|Release` after each clean
normal build/full CTest, separately to avoid recursive builds. It exercises public
installed targets from a moved space-containing prefix, native history/reopen and
the linked CLI adapter, installed/packaged CLI replay, complete-manifest removal
with unrelated sentinel and owned fixture cleanup. All 28 CTest cases remain.

M14 adds `example.history` (compiled README snippet) and `portfolio.replay` (exact
real CLI output, owned fixture and reference session). The original 26 registrations
remain; full suite now has 28. No original behavior check or warning is weakened.

M9-M13 adds synchronized API/close contention, full-retention checkpoint maintenance,
real CLI transcripts, bounded mixed benchmarks, workflow policy and docs registration.
Original 18 cases remain unchanged. Final local suite has 26 registrations; hosted
Windows/MSVC and Ubuntu/GCC jobs plus Linux sanitizer qualification are recorded
per exact SHA in [current evidence](../verification/M9_M13_DELIVERY.md). A recognized
unsupported TSan startup probe is a disclosed deferred check, never a clean race run.

M4-M8 extension: original 18 cases retained. `storage.contract` groups golden codec,
file validation, native I/O failures/ownership, every short-tail/snapshot prefix,
explicit repair, full-history snapshots and linear-model index/rebuild equivalence.
`recovery.process_kill` uses Python standard library to kill owned children at
eight write/ownership/snapshot checkpoints; fixtures are isolated in temp dirs.
`example.persistent` checks a real native WAL/snapshot suffix reopen. Final Debug
and Release each pass 21 CTest registrations. [Evidence](../verification/M4_M8_DELIVERY.md).

Optional bounded benchmarks live outside the correctness suite and use three
sequential Release trials, raw CSV and checked result/file-size equivalence.
No runtime timing thresholds, cold-start or physical power-loss certification.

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
