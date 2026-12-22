# Project status

<!-- CURRENT_CHECKPOINT -->
## Current continuation checkpoint

M1-M12 implemented and locally verified; M13 implemented/local checks passed, hosted verification pending; formal owner acceptance pending. Debug/Release 26/26 registrations each. M9-M12 published with hosted jobs green; M13 hosted verification pending.

Current authority: sequential M9-M13, including verified normal pushes. Public publication explicitly approved; no force push or visibility change.

Evidence: [M9-M13 report](docs/verification/M9_M13_DELIVERY.md). Next: finish M13 exact-SHA hosted checks.
<!-- /CURRENT_CHECKPOINT -->

As of 2026-12-23. Independent C++20 project in the supplied existing folder.

| Dimension | State |
|---|---|
| Requirements | Baseline complete for initial scope and later feature contracts |
| Feasibility | Tools/resources inspected; real C++20 Debug and Release builds passed |
| Architecture | Transparent hash/version-chain index, native WAL ownership/sync, strict replay, evidence-preserving repair, full-history checkpoints |
| Planning | Explicit sequential M9-M13 authorization; PUBLIC publication approved |
| Implementation | M1-M12 verified; M13 hosted checks pending |
| Verification | Debug 26/26; Release 26/26; examples passed |
| Formal acceptance | No milestone accepted by owner yet |
| Publication | M9-M12 published with hosted jobs green; M13 hosted verification pending. |

The persistent engine preserves historical values and tombstones across reopen,
native WAL synchronization, controlled process crashes, explicit tail repair and
snapshot/suffix replay. Shared/exclusive locks now synchronize instance calls;
join users before destruction. Full-history maintenance and the real CLI are
implemented. No retention cutoff, production or physical power-loss certification.

Next: finish M13 exact-SHA hosted qualification, then owner acceptance review.
M14/M15 require separate authorization. Current source/publication evidence:
[M9-M13 report](docs/verification/M9_M13_DELIVERY.md). Public publication is explicitly approved.
