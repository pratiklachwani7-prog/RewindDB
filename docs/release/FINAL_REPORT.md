# Final engineering report and acceptance recommendation

## Recommendation to the owner

Recommend reviewing M1-M6, M8-M9 and M11-M13 for acceptance of their implemented
bounded educational scope using the [consolidated requirements/evidence matrix](../verification/OWNER_ACCEPTANCE_REVIEW.md).
This is a recommendation, not a recorded decision or unconditional proof that all
reliability requirements passed. N08 allocation/exhaustion paths have review but
incomplete runtime qualification; decide follow-up before claiming full coverage.

M7/M10 require an explicit delivered-scope decision: snapshots preserve history
but have no measured startup acceleration; maintenance reclaims only redundant
checkpoints, preserving the entire canonical WAL. Do not accept claims of WAL
compression, retention or speedup that the implementation does not supply.
M13 has strict compiler diagnostics and executed sanitizers, but no separate
dedicated static-analysis report. Decide whether that additional check is required.

Recommend M14 portfolio acceptance based on compiled snippet, recorded actual CLI
replay, linked claims, local checks and exact-SHA six-job hosted qualification.
M15 recommendation is limited to candidate engineering once all candidate checks
below pass. Final release acceptance remains blocked on preceding owner decisions,
certification exclusions, license decision and separate publication authority.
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
published exact-SHA evidence are appended after execution. Maintainer review
was direct; no independent reviewer or hardware certification is represented.

M15 local results: previously nonexistent Debug/Release directories configured
and built serially with strict warnings and optional benchmark compilation.
**28/28 CTest passed in each**; all three C++ examples passed in each. Both configs
passed relocated installation and extracted-ZIP public consumers, real CLI replay,
complete-manifest removal/sentinel preservation and temporary cleanup. Local ZIP
is retained only under ignored `build-candidate-release/candidate/`.
M1-M14 are verified implementation checkpoints; M15 candidate engineering local
checks passed, with final release gate blocked. Accepted count remains **0/15**.
Hosted M15 qualification follows the implementation push; do not infer it here.

## Remaining owner decisions

1. Formal M1-M13 acceptance, including N08 evidence limits and M7/M10 scope.
2. Formal M14 and eventual M15 candidate engineering acceptance.
3. Preview certification exclusions/dedicated analyzer versus additional tests.
4. Separate license selection and release/tag/asset publication decision.

Continue only within recorded authority. No production, full durability, scaling,
universal race-freedom or exhaustive security certification is recommended.
