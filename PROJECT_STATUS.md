# Project status

As of 2026-12-23. M1-M14 verified; M15 candidate engineering locally verified, final release gate blocked. Hosted status: M14 six jobs passed; M15 exact-SHA hosted qualification pending.

M14 and conditional M15 candidate engineering authorized; all owner acceptance pending. No Release, tag, asset or license approval.

| Dimension | Current state |
|---|---|
| Requirements | F01-F14 implemented within disclosed scope; unresolved qualifications remain explicit |
| Implementation | M1-M14 verified; M15 candidate checks locally passed, final release gate blocked; 0 owner-accepted |
| Verification | Debug 28/28; Release 28/28; all documented examples checked |
| Publication | M14 six jobs passed; M15 exact-SHA hosted qualification pending; normal public-source pushes authorized |
| M14 | Portfolio, compiled snippet and real CLI replay implemented |
| M15 | Experimental candidate engineering; final release acceptance blocked on owner decisions |
| Release | No GitHub Release, tag, binary asset or license selection authorized |
| Learning | 25 topics, all Not Started; no file exceeds 600 lines |

[Latest verification](docs/verification/M15_CANDIDATE.md), [M1-M13 review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md),
[approved plan](docs/plans/FINAL_PHASE_PLAN.md), [roadmap](ROADMAP.md).

Snapshots retain full history/WAL and have no demonstrated startup speedup.
Maintenance only removes redundant checkpoints. Native sync is not hardware
power-loss certification. Allocator injection, synthetic overflow, large/cold
capacity and independent security review remain unperformed. Do not label these
passed or infer acceptance from implementation authorization.
