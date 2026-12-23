# Final engineering report and acceptance recommendation

## Recommendation to the owner

Recommend reviewing M1-M6, M8-M9 and M11-M13 for acceptance of their implemented
bounded educational scope using the [consolidated requirements/evidence matrix](../verification/OWNER_ACCEPTANCE_REVIEW.md).
This is a recommendation, not a recorded decision or unconditional proof that all
reliability requirements passed. N08 allocation-failure paths have review but no
controlled failure qualification. Keep that existing requirement open pending
tests or explicit reviewed disposition; the preview target does not waive it.
The separate approved revision-exhaustion criterion permits guard review.

M7/M10 require an explicit delivered-scope decision: snapshots preserve history
but have no measured startup acceleration; maintenance reclaims only redundant
checkpoints, preserving the entire canonical WAL. Do not accept claims of WAL
compression, retention or speedup that the implementation does not supply.
M13 has strict compiler diagnostics and executed sanitizers, but no separate
dedicated static-analysis report. Decide whether that additional check is required.

Recommend M14 portfolio acceptance based on compiled snippet, recorded actual CLI
replay, linked claims, local checks and exact-SHA six-job hosted qualification.
M15 recommendation is limited to the now-verified candidate engineering. Formal
closure remains blocked on N08 disposition and explicit owner decisions. Public
release separately requires its scope/licensing/publication decisions; the owner
can accept engineering while keeping release deferred.
**No milestone has been formally accepted by the owner.**

## Delivered work and evidence

- [M14 report](../verification/M14_PORTFOLIO.md): professional README, source-linked
  feature claims, accurate diagrams, historical API example, real CLI input/output,
  resume description, benchmark context and security/reliability boundaries.
- [M15 report](../verification/M15_CANDIDATE.md): candidate version policy, relative
  CMake exports for static library/CLI adapter, executable installation, isolated
  external consumer, relocation, local ZIP, manifest removal and platform gates.
- [Build/install procedure](BUILD_AND_INSTALL.md), [notes](RELEASE_NOTES.md),
  [known limits](KNOWN_LIMITATIONS.md), [acceptance matrix](ACCEPTANCE_MATRIX.md).

Preserved the engine, data format, original tests and all user data. No sibling
project touched, destructive Git, visibility change, automatic repair, release,
tag, binary upload, license selection or security-setting change performed.

## Results

M14: Debug/Release 28/28 each, all three C++ examples in both builds, real CLI
replay and six hosted jobs passed on `3d1727d`. M15 clean candidate results and
published exact-SHA evidence follow. Maintainer review
was direct; no independent reviewer or hardware certification is represented.

M15 local results: previously nonexistent Debug/Release directories configured
and built serially with strict warnings and optional benchmark compilation.
**28/28 CTest passed in each**; all three C++ examples passed in each. Both configs
passed relocated installation and extracted-ZIP public consumers, real CLI replay,
complete-manifest removal/sentinel preservation and temporary cleanup. Local ZIP
is retained only under ignored `build-candidate-release/candidate/`.
M1-M14 are verified implementation checkpoints; M15 candidate engineering local
and hosted checks passed, with final acceptance gates unresolved. This is not an
unqualified 15/15 requirements pass. Accepted count remains **0/15**.

Independently verified published implementation:
`ce0f95a5f6ae62e38765f4a7061e2a24f7bb8170`. Local HEAD and remote main matched before
this documentation refresh. [Run 51151916771](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51151916771)
completed successfully on that exact SHA in all six jobs. Existing logs confirmed:
Windows/MSVC and Ubuntu/GCC Debug/Release each 28/28 plus installed/extracted-ZIP
consumer, relocation, CLI and removal; ASan/UBSan 28/28; TSan supported=true and
executed concurrency 1/1. No installation/build was repeated for the refresh.

Documentation and learning checks are recorded in [M15 evidence](../verification/M15_CANDIDATE.md).
All 25 topics remain Not Started. No continuation split is necessary while each
Markdown document stays under 600 lines. A documentation-only commit follows the
implementation; verify that commit's own remote SHA/CI rather than confusing it
with the implementation SHA above.

## Truly remaining mandatory work

Under the unchanged N08 contract, bounded allocation-failure qualification is the
remaining test-engineering gap before unqualified requirements acceptance. Verify
propagation and unchanged values/history/head, including persistent preparation
before WAL publication; fix any defects revealed. No known failing ordinary test
or additional engine feature has been identified for the disclosed preview scope.
No allocator test or fix was performed by this documentation-only continuation.

The owner could instead request an explicit reviewed scope deviation; that must
update requirements/criteria/risk records and keep excluded coverage Not verified.
This is a separate decision, not the default recommendation or an automatic waiver.
Dedicated static analysis is unresolved as an owner quality-gate choice; compiler
warnings and sanitizers are already verified. Physical power-loss, large/cold
capacity and independent security qualification are mandatory only before stronger
related claims, provided the owner explicitly accepts preview exclusions.

## Remaining owner decisions

Use [one consolidated M1-M15 decision](OWNER_DECISION.md):

1. Formal acceptance of each milestone's delivered engineering scope or follow-ups.
2. N08: bounded failure qualification before closure (recommended), or explicit
   reviewed deviation retaining Not verified coverage.
3. M7 full-WAL/no-speedup snapshot scope, M10 duplicate-checkpoint-only maintenance,
   other preview certification exclusions and whether an analyzer is required.
4. Close as an unreleased candidate after requirement gates resolve, or defer for
   release work. License choice and Release/tag/asset authority remain separate
   decisions if a public binary release is desired; none is inferred or requested
   as permission to acknowledge the unreleased engineering candidate.

Continue only within recorded authority. No production, full durability, scaling,
universal race-freedom or exhaustive security certification is recommended.
