# Project status

As of 2026-12-23. M1-M14 verified; M15 candidate engineering locally and hosted
verified within its documented scope. Final release/requirements acceptance is
blocked on owner decisions and the unresolved N08 allocation-failure evidence.

M14 and conditional M15 candidate engineering authorized; all owner acceptance pending. No Release, tag, asset or license approval.

| Dimension | Current state |
|---|---|
| Requirements | F01-F14 implemented within disclosed scope; unresolved qualifications remain explicit |
| Implementation | M1-M14 verified checkpoints; M15 candidate engineering checks passed; no unqualified all-requirements pass; 0 owner-accepted |
| Verification | Debug 28/28; Release 28/28; all documented examples checked |
| Publication | M15 implementation `ce0f95a`, run 51151916771, all six jobs passed; verified normal source pushes authorized |
| M14 | Portfolio, compiled snippet and real CLI replay implemented |
| M15 | Clean Windows/Linux candidate checks passed; final acceptance remains blocked |
| Release | No GitHub Release, tag, binary asset or license selection authorized |
| Learning | 25 topics, all Not Started; no file exceeds 600 lines |

[Latest verification](docs/verification/M15_CANDIDATE.md), [M1-M13 review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md),
[approved plan](docs/plans/FINAL_PHASE_PLAN.md), [roadmap](ROADMAP.md).

Verified implementation SHA: `ce0f95a5f6ae62e38765f4a7061e2a24f7bb8170`.
[Hosted run 51151916771](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51151916771):
four normal jobs each passed 28/28 plus install/package/removal checks; ASan/UBSan
28/28 and actually executed TSan concurrency 1/1. Documentation corrections follow
that implementation; compare current main with its own exact-SHA workflow.
[One consolidated owner decision](docs/release/OWNER_DECISION.md) covers M1-M15.

Snapshots retain full history/WAL and have no demonstrated startup speedup.
Maintenance only removes redundant checkpoints. Native sync is not hardware
power-loss certification. Allocator injection, synthetic overflow, large/cold
capacity and independent security review remain unperformed. N08 is an existing
requirement, not an automatically excluded certification: allocation-failure
evidence needs follow-up or an explicit reviewed requirements deviation. Do not
label it passed or infer acceptance from implementation authorization.
