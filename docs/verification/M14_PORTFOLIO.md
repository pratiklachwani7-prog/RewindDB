# M14 portfolio implementation and checkpoint

Owner explicitly authorized M14 implementation and conditional M15 experimental
candidate engineering. This report records verification separately from formal
owner acceptance, which remains Pending for every milestone.

## Requirements, design and execution

M14/N09 requires reproducible presentation grounded in M13 evidence. The approved
[final-phase plan](../plans/FINAL_PHASE_PLAN.md) uses existing public API/CLI seams.
No engine behavior, file format or retention policy changes were needed.

- README feature contracts link to source/design and behavioral evidence.
- Its full C++ program matches compiled `examples/history.cpp` exactly.
- `verify_portfolio.py` rejects snippet drift, replays actual captured CLI stdout,
  checks owned WAL/checkpoint results and executes the CLI reference example.
- [Portfolio guide](../portfolio/PORTFOLIO.md) contains the real input/output links,
  resume description, trade-offs, recovery/concurrency explanation and limits.
- Diagrams distinguish volatile state from prepare/append/sync/publish and strict
  replay; full WAL retention and redundant-checkpoint removal are explicit.
- Dated benchmark observations link to raw reports; no timing rerun or fabricated
  output/screenshot, speedup or production guarantee is introduced.

Observed RED: the new portfolio check exited 1 with `README C++ must match the
compiled examples/history.cpp exactly`. Updated README to the compiled example,
then captured actual CLI output and replayed successfully without recording.
This is documentation drift/replay verification; no engine TDD cycle is invented.

## Verification state

Local full Debug/Release and hosted exact-SHA checks must complete before the M15
engineering entry checkpoint. Results are recorded below as observed. Formal M14
acceptance remains an owner decision; authorization is already present.

Observed local results: serial Debug/Release configure/build succeeded, full CTest
**28/28 passed each**, all three C++ examples exited zero in both configurations,
and both portfolio replays passed. README build commands were executed locally;
CI repeats platform-specific procedures. Hosted exact-SHA qualification follows
the implementation commit. Learning count: 24, all Not Started; no split required.

## Hosted checkpoint and M15 entry

Published `3d1727de51c7faae0df3e75e5a42c8164f63c7ab`; local/remote SHA matched.
[Run 51149664670](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51149664670)
passed all six jobs: Windows/Ubuntu Debug/Release, ASan/UBSan and TSan. The TSan
instrumented-test step executed. M14 implementation checkpoint is verified, while
formal owner acceptance stays Pending. Explicit conditional M15 authority is
recorded in the plan. These engineering entry gates are satisfied; final release
acceptance remains blocked on owner decisions and candidate-specific checks.

M1-M13 recommendation remains evidence-based and pending owner decision; the
[review](OWNER_ACCEPTANCE_REVIEW.md) preserves unperformed certifications.
