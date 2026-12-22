# M9-M13 reviewed local and publication plan

Explicit mission authorizes sequential M9-M13, local commits and safe publication.
Formal owner acceptance remains pending independently. Baseline main `38a15c5`.
Remote origin is the intended owner/repository and its main already matches this
baseline (published before this execution). It is PUBLIC, so no pushes until the
user changes it to private or explicitly approves public publication. No visibility
change is authorized. Continue local work while that decision is pending.
The user subsequently explicitly approved PUBLIC publication. Pushes may proceed
after scans/verification; owner/default branch/remote baseline have been verified.

## M9: concurrency

Public Database/PersistentDatabase seams are already authorized. Add per-instance
shared_mutex: shared reads, exclusive writes/save-state publication/snapshot.
Persistent lock precedes private memory-state lock; no reverse acquisition.
Keep exclusive writer lock over candidate construction, WAL sync and pointer swap.
Preserve existing same-owner read-only fault-hook observations through scoped
thread-local callback ownership; reject mutation/close reentry before locking.
Add coordinated idempotent close(). Destruction itself still requires callers to
join users first: no library can legalize use-after-destruction. Bounded barrier/
promise tests cover shared readers, unique writer revisions, tombstone/recreation,
snapshot and close contention. No unbounded stress. TSan via M13 where supported.

## M10: full-history storage maintenance

No historical records are redundant in the current canonical WAL. Do not remove
events, invent retention or rotate authoritative history. Implement explicit
compact() maintenance that validates disk against memory, reclaims only the
redundant optional snapshot (which duplicates the retained WAL), and leaves WAL
bytes untouched. Exclusive wrapper ownership/lock excludes active mutation.
Rebuild still works if interrupted before/after optional checkpoint removal;
never remove orphan evidence or unknown files. Return measured before/after bytes
and duration. Idempotent no-op if no snapshot; corruption refuses maintenance.
Tests preserve every history/query and inject termination around removal.

## M11: CLI

Line-oriented adapter around the actual PersistentDatabase. OPEN path (exclusive
engine lifecycle), PUT/GET/GET key AT revision/DELETE/EXISTS/HISTORY/SNAPSHOT/
COMPACT/INFO/CLOSE/HELP/EXIT. Exact arity and numeric conversion, quoted tokens
with spaces, hex: byte encoding for binary values/keys; bounded line length.
No shell execution, implicit repair or arbitrary-file overwrite. Tests real
transcripts, malformed grammar, binary/quoted inputs, reopen, exit/error handling.

## M12: performance

Extend optional bounded Release benchmark for DELETE, 2-reader/2-writer work,
maintenance size/time/reopen and storage growth. Keep M8 raw baseline. Record
three trials, min/median/max, setup/warm state, memory and same native-sync settings.
No speculative optimization or mismatched before/after comparisons. Keep correct
simple implementation when data does not justify added complexity.

## M13: CI

Windows/Linux Debug/Release full suite, CLI smoke, docs, history hygiene. Read-only
permissions and pinned checkout, no pull_request_target/untrusted PR script
interpolation. Optional supported Linux ASan/UBSan and separate TSan configurations.
Policy checks locally; inspect actual exact-SHA hosted results only after permitted
push. If blocked, record CI unverified and preserve all local preparation/commits.

Every milestone: bounded RED/GREEN -> Debug/Release -> examples -> review -> docs,
learning notes (<=600 lines) -> local conventional commit -> eligible push/remote
SHA/CI check. No force pushes, visibility changes or M14/M15 implementation.
