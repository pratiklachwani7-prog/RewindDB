# Project status

## Final mission: review prepared, authorization pending

The [M1-M13 owner review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md) consolidates
requirements, evidence, limitations and outstanding checks. All 13 acceptances
remain pending. The [M14/M15 proposal](docs/plans/FINAL_PHASE_PLAN.md) awaits explicit
implementation authority; neither milestone has started. No release is published.
The current mission authorizes this review and verified normal source pushes.

<!-- CURRENT_CHECKPOINT -->
## Current continuation checkpoint

M1-M13 implemented and locally verified; formal owner acceptance pending. Debug/Release 26/26 registrations each. M9-M13 published; all implementation CI runs green, including ASan/UBSan and actual TSan concurrency.

Current authority: final acceptance review and verified normal source pushes; M14/M15 implementation awaits authorization. Public publication explicitly approved; no force push or visibility change.

Evidence: [M9-M13 report](docs/verification/M9_M13_DELIVERY.md). Next: owner review, then separately authorized M14/M15.
<!-- /CURRENT_CHECKPOINT -->

As of 2026-12-23. Independent C++20 project in the supplied existing folder.

| Dimension | State |
|---|---|
| Requirements | Baseline complete for initial scope and later feature contracts |
| Feasibility | Tools/resources inspected; real C++20 Debug and Release builds passed |
| Architecture | Transparent hash/version-chain index, native WAL ownership/sync, strict replay, evidence-preserving repair, full-history checkpoints |
| Planning | Explicit sequential M9-M13 authorization; PUBLIC publication approved |
| Implementation | M1-M13 verified; formal acceptance pending |
| Verification | Debug 26/26; Release 26/26; examples passed |
| Formal acceptance | No milestone accepted by owner yet |
| Publication | M9-M13 published; all implementation CI runs green, including ASan/UBSan and actual TSan concurrency. |

The persistent engine preserves historical values and tombstones across reopen,
native WAL synchronization, controlled process crashes, explicit tail repair and
snapshot/suffix replay. Shared/exclusive locks now synchronize instance calls;
join users before destruction. Full-history maintenance and the real CLI are
implemented. No retention cutoff, production or physical power-loss certification.

M13 implementation passed its exact-SHA six-job hosted qualification. Next: owner acceptance review.
M14/M15 require separate authorization. Current source/publication evidence:
[M9-M13 report](docs/verification/M9_M13_DELIVERY.md). Public publication is explicitly approved.
