# Candidate guarantees and qualification limits

Target: experimental educational preview. Candidate engineering authority is
recorded; owner acceptance and release publication are not recorded.

| Area | Supported/observed | Limit or additional check |
|---|---|---|
| Values/history | Owned bytes, contiguous revisions, immutable events and tombstones; public API regression | Total history unbounded; no retention or transaction API |
| Persistent acknowledgement | Native append/sync before candidate publication; bounded faults/restarts | No hardware power-cut/drive-cache or OneDrive namespace certification |
| Recovery | Strict checked replay, explicit short-tail repair with evidence backup | No automatic repair, no corruption skipping; complete unacknowledged writes can replay |
| Snapshots | Full-history checkpoint and validated overlap/suffix | 64 MiB cap; WAL retained; no demonstrated startup speedup |
| Maintenance | Removes redundant snapshot; historical answers/WAL unchanged | No canonical WAL shrinking, event pruning or retention cutoff |
| Threads | Shared/exclusive synchronization; bounded contention/close and hosted TSan paths | Caller joins before destruction; no fairness or universal race-freedom proof |
| Errors | Input rejection leaves state; I/O failure poisons handle | No allocator-failure injection or synthetic revision-exhaustion runtime qualification |
| Security | Bounded framing, owned values, local CLI, accidental-damage CRC | CRC is not authentication; malicious same-user tampering/total-resource exhaustion and independent audit unqualified |
| Performance | Dated raw bounded warm trials, real storage/memory accounting | No production SLA, cold/large-scale or causal snapshot/compaction speedup claim |
| Packaging | Static CMake targets and local ZIP procedure | No cross-toolchain ABI, signing, bit-identical-build certification, system installer or chosen license |
| Quality | Strict warnings, deterministic public tests, ASan/UBSan/TSan execution evidence | No separate dedicated static-analyzer report or independent reviewer |

## Mandatory gates still requiring a decision

Before final preview release acceptance: owner must decide M1-M15 acceptance and
M7/M10 delivered scope, resolve N08's incomplete failure-path qualification, decide
whether a dedicated analyzer is mandatory, and explicitly accept the preview's
certification exclusions or request additional work. Candidate-specific required
local and hosted installation/regression checks passed on exact source ce0f95a.
No requirement is marked passed merely because it is listed here. N08 remains an
existing open requirement: controlled allocation-failure tests are the default
remaining work before unqualified acceptance, or the owner must explicitly request
a reviewed requirements deviation that retains Not verified status. See the
[single owner decision](OWNER_DECISION.md). Disclosure is not a waiver.

Before any public binary distribution: separate license decision and explicit
Release/tag/asset publication authority remain necessary. No legal permission is
inferred from public source hosting. Nothing in this report chooses a license.

Allocator injection is not merely an optional stronger-claim test: the existing
N08 allocation-failure contract needs evidence or explicit reviewed disposition.
The approved revision-exhaustion criterion separately allows guard review; a
bounded revision-limit seam is additional evidence before runtime-qualified claims.
Physical power-cut/storage/filesystem qualification is mandatory before certified
power-loss claims. Large/cold/concurrent workload studies are mandatory before
capacity/scaling claims. Authentication/adversarial tamper resistance requires a
new approved design; existing CRC framing cannot establish it. These are future
claim gates, not completed tests or hidden exemptions.
