# M4-M8 local execution plan

2026-12-22 continuation explicitly authorizes sequential local M4-M8 work.
Predecessors are locally verified; formal owner acceptance remains pending and
is not inferred. Existing plans require evidence/checkpoint review before the
next milestone; no separate owner-accepted predecessor rule appears in AGENTS.
No publication or unrelated project changes.

## M4: reviewed persistence slice

Freeze the proposed v1 header/framing with independent golden CRC/byte tests.
Add bounded streaming decoding and strict corruption/truncation errors. Add
explicit Database save/load exports using globally ordered events; never mutate
the source or overwrite an existing target. Export is not a durable live engine.
Test reopen/history, binary/tombstone, malformed inputs, versions, lengths,
truncations and I/O errors. Verify Debug/Release/examples before M5.

## M5: reviewed WAL slice

Add a thread-confined PersistentDatabase wrapper, native RAII file ownership,
exclusive process lock, append loops and OS sync before memory publication.
Prepare a full candidate state before append: simple and exception safe, though
O(total history) per write. Record this baseline for M8 rather than prematurely
inventing transactional container reservations. Poison handle after I/O failure;
reads also fail until reopen. Validate/replay the complete WAL on open. Test
exclusive ownership, reopening, tombstones, failed append/sync and revision order.
Use injectable native-I/O boundary hooks only for owned test fixtures.

## M6: reviewed recovery slice

Strict open preserves incomplete tails and corruption. Expose read-only recovery
inspection with verified boundary; explicit repair copies original evidence
before truncation/sync under exclusive ownership. Corrupt complete frames never
repair automatically. Tests truncate at every byte, repeat recovery, inject
write/sync failures and terminate child processes at before/after commit points.
No power-loss certification. Verify before M7.

## M7: reviewed snapshot slice

Record snapshot-generation ADR before code. Use a single atomically replaced
snapshot checkpoint containing full history, a head/floor and integrity checks.
Keep the complete WAL, validate overlap against snapshot events and replay only
the suffix. Publication through native replacement after sync; never retire WAL.
Strictly reject corrupt snapshots. Tests empty/history/tombstone/recreation,
snapshot plus suffix, replacement failure and interrupted publication.

## M8: reviewed indexing slice

Measure bounded PUT/GET/GET AT/HISTORY/reopen/snapshot reopen, process memory and
file sizes. Compare candidate read indexes under identical datasets; retain the
current hash/vector/binary-search scheme if a simpler candidate does not improve
measured cost. Correctness/differential tests precede performance claims. No new
tree structure, retention or concurrency. Record limitations and owner checkpoint.

## Common gates

Each milestone: public-seam RED -> GREEN, affected regression, serial Debug and
Release, both examples, diff/document checks, review, learning entry and local
Conventional Commit. Tests own unique temporary directories only. All human
Markdown stays <=600 lines. OS-dependent guarantees remain explicitly qualified.
