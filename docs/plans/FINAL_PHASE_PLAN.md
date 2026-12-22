# Authorized final-phase implementation plan

## Recorded owner authorization

The owner explicitly approved M14 implementation and M15 experimental candidate
engineering conditional on the verified M14 checkpoint and existing entry gates.
Target: experimental educational preview. M1-M13 acceptance remains undecided;
prepare an evidence-based recommendation. Formal acceptance is distinct from
implementation authority. No GitHub Release, tag, binary asset or license choice
is authorized. Normal verified source commits/pushes are authorized.

M14 seams: compiled public API example, real CLI replay, documented snippet/source
agreement and existing examples. M15 seams: installed CMake consumer and installed
CLI, isolated removal manifest, and existing recovery/concurrency regression APIs.
These are the test interfaces approved by the plan; no new seam approval needed.
Use serial builds and bounded fixtures. Measured free RAM before work: about
1.69 GiB; no heavy benchmark rerun, parallel build or dependency installation.

M15 engineering entry requires M14 local checks and exact-SHA hosted CI green,
accurate M14 report and explicit M15 authority (now present). Formal acceptance
of M1-M14 remains a final release-acceptance gate, not permission to prepare the
conditionally authorized candidate. No owner decision is inferred from green CI.

## Historical proposal

2026-12-23. The final mission authorizes the consolidated review, documentation
maintenance and verified normal pushes. Existing records require separate M14/M15
implementation authorization. This proposal makes that decision concrete; it does
not record approval. [Owner review](../verification/OWNER_ACCEPTANCE_REVIEW.md).

## M14 proposal: evidence-based portfolio

After explicit M14 authorization, work on M14 alone:

1. Refine README and a portfolio guide with links from every feature/performance
   claim to implementation or dated evidence. Preserve educational scope.
2. Add architecture diagrams reflecting native sync before publication, strict
   replay, full WAL retention and shared/exclusive instance locking.
3. Capture real CLI sessions in owned temporary directories: historical lookup,
   deletion/reinsertion, reopen, snapshot and maintenance. Run both C++ examples.
4. Verify documented build commands and snippets; audit local links and Markdown
   lengths. Provide measured benchmark context and a resume-ready description.
5. Publish an M14 acceptance report, update status/handover and learning references,
   commit/push normally, compare remote SHA and inspect exact-SHA hosted CI.

No engine redesign, invented demo output, new performance promise or formal owner
acceptance is included. M14 acceptance remains a separate recorded decision.

## M15 proposal: experimental candidate engineering

After explicit M15 authorization and the preceding checkpoint, work on M15 alone:

1. Define a version/candidate policy based on the existing `0.1.0` project version;
   label experimental API/format compatibility honestly. Prepare a local candidate.
2. Add CMake install/export/package metadata for library, headers and CLI, with
   dependency discovery for consumers. Use owned build/staging paths only.
3. Add meaningful installed-consumer and CLI smoke checks, including a path with
   spaces, and manifest-based removal/cleanup confined to owned staging directories.
4. Perform clean serial Windows builds and hosted clean Windows/Linux checks;
   run persistence/recovery/concurrency regressions and isolated install checks.
   Reproducible means repeatable procedure, not an unmeasured bit-identical binary.
5. Prepare release notes, known limitations, final technical report and release
   acceptance matrix mapping every requirement to evidence or an unresolved gate.
6. Update required documentation and relevant nonduplicate learning topics, review
   staged changes/secrets, commit/push normally and verify remote SHA and CI.

Formal M1-M14 acceptance, owner resolution of scope/certification exclusions and
all mandatory candidate checks are prerequisites to final release acceptance.
If a prerequisite is unresolved, preserve candidate work and mark release blocked.
Do not weaken warnings/tests or change retention semantics to obtain a pass.

## Publication boundary

Normal verified source commits are authorized for the existing public repository.
This proposal does **not** authorize GitHub Release publication, release tags or
uploaded binary assets. Once a concrete candidate and evidence are ready, request
the applicable explicit release decision. Do not choose a software license for
the owner or imply that a public repository grants a license.

## Independent work while awaiting a decision

Complete and publish the M1-M13 review packet; refresh bounded baseline checks;
repair stale status/traceability entries; preserve all 23 Not Started learning
topics. Do not start M14 demos/portfolio implementation or M15 packaging early.
