# Consolidated M1-M15 owner acceptance decision

**Prepared for review; no owner decision recorded.** This is the single closure
packet for all 15 milestones, not fifteen separate approval requests. Implementation
authority, maintainer verification, requirements acceptance and public release
permission are different decisions. Current formally accepted count: **0/15**.

## Verified baseline

Published implementation: `ce0f95a5f6ae62e38765f4a7061e2a24f7bb8170`.
[Run 51151916771](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51151916771)
independently verified successful on that SHA. Windows/Linux Debug/Release each
passed 28/28 plus installed/ZIP consumers, relocation, CLI and confined removal;
ASan/UBSan passed 28/28; supported TSan actually executed and passed 1/1.
These checks cover bounded fixtures. All existing original tests remain.

## One acceptance matrix

All rows await the owner's explicit response. A recommendation below never marks
an unresolved requirement passed. N08 is cross-cutting and qualifies relevant rows.

| Milestone | Delivered evidence | Acceptance recommendation / qualification | Owner decision |
|---|---|---|---|
| M1 Foundation | [Initial evidence](../verification/INITIAL_CORE.md), clean hosted platform builds | Accept lightweight C++20/CMake/CTest foundation | Pending |
| M2 Core | [Core report](../verification/INITIAL_DELIVERY.md), original nine public tests | Accept tested CRUD/validation/revisions; N08 failure-path acceptance remains open | Pending |
| M3 History | [Versioning](../verification/M3_VERSIONING.md), original nine history cases | Accept tested owned history/tombstones/boundaries; N08 qualification applies | Pending |
| M4 Storage | [Codec evidence](../verification/M4_M8_DELIVERY.md), golden bytes/corruption/roundtrip | Accept checked v1 export/import; export alone is not live durability | Pending |
| M5 WAL | [Native writer evidence](../verification/M4_M8_DELIVERY.md), sync/I/O/ownership cases | Accept native-sync ordering and tested failures; allocator N08 and physical durability remain distinct | Pending |
| M6 Recovery | [Recovery/process kills](../verification/M4_M8_DELIVERY.md), repeat prefix/explicit repair | Accept tested strict replay and evidence preservation; no physical power-cut certification | Pending |
| M7 Snapshots | [Snapshot evidence](../verification/M4_M8_DELIVERY.md), overlap/suffix/publication checks | Explicitly accept full-history, 64 MiB checkpoint with full WAL retained; no startup acceleration | Pending |
| M8 Indexing | [Raw comparison](../benchmarks/M8_REPORT.md), differential model checks | Accept measured bounded experiment; no capacity/scaling claim | Pending |
| M9 Concurrency | [Concurrency evidence](../verification/M9_M13_DELIVERY.md), supported TSan execution | Accept synchronized instance calls and close contract; callers join before destruction | Pending |
| M10 Maintenance | [Maintenance](../architecture/COMPACTION.md), unchanged WAL/history, interruption checks | Explicitly accept redundant-checkpoint removal only; no WAL compression/pruning/retention | Pending |
| M11 CLI | [Grammar](../architecture/CLI.md), real binary/error/reopen transcripts | Accept bounded local adapter; no SQL/network/implicit repair | Pending |
| M12 Measurement | [Three raw trials](../benchmarks/M12_REPORT.md) and limitations | Accept dated warm workload observations, not performance guarantees | Pending |
| M13 Quality | [CI evidence](../verification/M9_M13_DELIVERY.md), exact-SHA six-job runs | Accept executed compiler/sanitizer/platform checks; no dedicated analyzer or independent audit claimed | Pending |
| M14 Portfolio | [M14 report](../verification/M14_PORTFOLIO.md), compiled snippet and real replay | Accept evidence-linked portfolio checkpoint; no invented sessions/numbers | Pending |
| M15 Candidate | [M15 report](../verification/M15_CANDIDATE.md), clean install/package/consumer/removal and six jobs | Accept candidate engineering only after resolving requirement/owner gates; no public release implied | Pending |

## Mandatory N08 disposition

The SRS already requires allocation failures to propagate without changing logical
state. There is code review of allocation/publication ordering, but **no injected
allocation-failure qualification**. Ordinary tests and sanitizers do not exercise
controlled bad_alloc paths. It is not legitimate to call N08 fully passed merely
because the preview is educational or because this packet discloses the gap.

Default recommendation under the unchanged requirement: keep N08 open and perform
bounded deterministic public-API allocation-failure tests before unqualified
requirements acceptance. Cover representative new-key/update/history paths and
persistent candidate/encoding preparation; verify prior values/history/head stay
unchanged and no rejected mutation is acknowledged/appended. Any discovered defect
needs correction and affected regressions. This is remaining test engineering,
not a known demonstrated engine defect or a reason to rebuild completed features.

Alternatively, the owner may explicitly request a reviewed experimental-scope
requirements change/deviation. That must update the SRS/criteria/risk/closure
records and keep excluded qualification **Not verified**, rather than mark it
passed. This document proposes no automatic waiver. A general milestone approval
alone is not an explicit N08 disposition.

Revision exhaustion also has no injected runtime test. The existing
[acceptance criterion](../requirements/ACCEPTANCE_CRITERIA.md) explicitly permits
guard review instead of exhausting uint64 through bounded public tests; that
review is recorded. Do not invent a mandatory exhaustion test contrary to that
criterion. A bounded seam would be required for a stronger runtime-qualified claim.

## Other qualification and release gates

Hardware power loss/OneDrive namespace durability, large/cold scaling, malicious
tamper resistance, independent audit and bit-identical/signing qualification are
not performed. Recommend explicit exclusion from this educational preview's
claims, subject to owner agreement; they are mandatory before stronger related
claims. This does not exclude N08 automatically. CRC is not authentication.

Compiler diagnostics and sanitizers are verified. There is no separate dedicated
static-analyzer report. Decide whether one is mandatory for this preview before
closing the quality gate; do not call such a run already passed. No other failing
mandatory candidate install/build/regression check is known in the delivered scope.
No new engine feature is required for the disclosed preview unless the owner
rejects the delivered snapshot/maintenance scope or failure tests reveal a defect.

## Consolidated response to record

The owner can reply once with all decisions, using the following fields:

1. **M1-M15:** accept the delivered engineering scope in the matrix (subject to
   the N08 disposition), or name milestone-specific required follow-ups.
2. **N08:** require the bounded allocation-failure qualification before closure
   (recommended), or explicitly request a reviewed requirement deviation with
   that qualification remaining Not verified. No silent waiver.
3. **Scope/quality:** accept the stated M7/M10 limits and preview certification
   exclusions; say whether a dedicated analyzer is required, or specify follow-ups.
4. **Closure/publication:** close as an unreleased engineering candidate after
   the accepted requirement gates are resolved, or defer closure for release work.
   A later license selection and explicit Release/tag/binary-upload authorization
   are separate if public binary release is desired; no such permission is inferred.

Engineering acceptance may leave public release deferred. Choosing a license or
publishing a release is not required merely to acknowledge the unreleased candidate.
No acceptance label changes until an explicit owner response is actually recorded.
