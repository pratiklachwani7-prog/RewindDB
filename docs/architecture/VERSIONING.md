# Revision semantics

- Revision type: uint64. Zero represents the empty database boundary.
- Every successful PUT, including an identical value, consumes the next global
  revision. A successful deletion also consumes one. Failed operations and reads
  consume none. Missing-key deletion is a no-op returning absence.
- Check exhaustion before mutation and throw `revision_exhausted`; never wrap.
- M2 GET returns the revision of that key's latest PUT. The global revision may
  be higher because another key changed or a key was deleted.
- New M2 instances start at zero. M2 neither retains nor promises access to past
  revisions. Durable restart continuity starts with M4-M6.

## M3 contract, specified now and implemented later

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
No history API appears in the M2 header. Reopened durable databases must preserve
event numbers. Snapshots and full-history compaction preserve all events until an
explicit retention policy is introduced. Queries below a future retention floor
must report `history_expired`, not conflate expiry with a missing key.
