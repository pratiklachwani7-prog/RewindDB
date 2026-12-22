# Revision semantics

- Revision type: uint64. Zero represents the empty database boundary.
- Every successful PUT, including an identical value, consumes the next global
  revision. A successful deletion also consumes one. Failed operations and reads
  consume none. Missing-key deletion is a no-op returning absence.
- Check exhaustion before mutation and throw `revision_exhausted`; never wrap.
- GET returns the revision of that key's latest live PUT. The global revision may
  be higher because another key changed or a key was deleted.
- New in-memory instances start at zero. M3 retains all events during that
  object's lifetime. Durable restart continuity starts with M4-M6.

## M3 implemented contract

History is immutable, globally ordered mutation events grouped by key. Deletion
is a tombstone with no value; an empty string is a real value. Reinsertion appends
a new PUT. `get_at(key, r)` chooses the last event whose revision <= r. No event
or a tombstone means absence. r=0 is valid and always absent; r greater than the
database head is `invalid_revision`, never clamped. `history(key)` returns copies
in ascending order, including deletion events. Missing history is an empty list.

```mermaid
flowchart LR
    Q[Validate key and revision] --> H[Find key chain]
    H --> B[Upper bound requested revision]
    B --> P[Previous event if any]
    P --> R[Value copy or absence for tombstone/no event]
```

No wall-clock interpretation or cross-database revision comparison is supported.
M3 exposes `get_at` and `history` through the Database API. Reopened durable databases must preserve
event numbers. Snapshots and full-history compaction preserve all events until an
explicit retention policy is introduced. Queries below a future retention floor
must report `history_expired`, not conflate expiry with a missing key.

## Representation and invariants

The index maps each owned binary key to a nonempty `vector<Version>`. Each record
contains an owned value, global revision and `VersionKind::put` or `tombstone`.
Tombstones carry an empty string; an empty PUT is distinguished by its kind.
Every chain is strictly revision-sorted, though another key can create gaps.

Only mutation paths append to chains. They never replace or edit an earlier
record. Both history and historical reads return copies; callers may edit them
without changing stored events. Identical PUT values still append new records.
A tombstoned key remains indexed, so recreation extends the original chain.

GET AT validates the key before the revision, then uses `upper_bound` to find the
first event after the boundary and takes its predecessor. No predecessor or a
tombstone yields absence. Current GET/EXISTS inspect the final event directly.
No mutation, counter increment or pruning occurs on a read. A shared revision
boundary across keys reconstructs a past state in this thread-confined engine;
this is not a concurrent snapshot object or a persisted snapshot.

## Persistence handoff

Version records are suitable for later field-based serialization, including
global sequence numbers and explicit operation kinds. Do not serialize C++
struct layout, enum representation, container pointers or padding. Per-key
history has global revision gaps: M4 must reconstruct a globally ordered event
stream across keys before writing/replaying sequential WAL records. Disk format
validation and restart revision continuity remain M4-M6 work, not M3 features.

M4-M8 continuation now implements that handoff: globally sorted exports, sequential
WAL replay, full-history snapshots plus validated suffix reconstruction. Historical
semantics are unchanged. No implicit retention floor, key pruning or revision reuse.
See [API](API_DESIGN.md) and [delivery evidence](../verification/M4_M8_DELIVERY.md).
