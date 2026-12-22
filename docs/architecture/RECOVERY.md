# Recovery and snapshots

M6 recovery and M7 snapshot integration are implemented and locally verified on Windows.

```mermaid
flowchart TD
    O[Open with exclusive process ownership] --> H[Validate format/header]
    H --> S[Load validated snapshot if present]
    S --> W[Validate sequential WAL suffix into candidate state]
    W --> D{Record outcome}
    D -->|Complete valid| A[Apply event once]
    A --> W
    D -->|Clean EOF| P[Publish reconstructed state]
    D -->|Short final frame| R[Report valid prefix and tail; require explicit repair mode]
    D -->|Invalid frame/header/version| F[Refuse open; preserve files]
    R --> T[In repair mode save evidence, truncate to verified boundary, sync]
    T --> P
```

Default opening is read-only with respect to recovery repair: an incomplete tail
returns a typed recoverable-tail report, without truncating user bytes. Explicit
repair may retain the validated prefix after preserving evidence. A checksum
mismatch in a complete frame is corruption even if it is the last frame. Never
scan forward for a convenient magic string or silently skip damaged records.

Public APIs: `PersistentDatabase::inspect(path)` returns head, verified byte
boundary and incomplete-tail flag under exclusive ownership without modifying
the file. `repair_tail(path, evidence)` explicitly copies the original to a new
evidence file, synchronizes it, then truncates/synchronizes the verified prefix.
If evidence cannot be preserved, repair refuses. Missing files are never created
by inspection/repair. Full-record corruption is refused without a backup/truncate.

Snapshots contain format/version, head revision, retained-history floor, ordered
key chains and integrity checks over all encoded content. Preserve tombstones and
all retained events, not merely latest values. Bound counts and lengths on load.

```mermaid
flowchart LR
    L[Capture consistent head under lock] --> T[Write temporary snapshot]
    T --> V[Validate and sync snapshot]
    V --> A[Publish atomic manifest/replacement through OS adapter]
    A --> D[Sync namespace where supported]
    D --> R[Only then retire covered WAL segments]
```

Initially hold exclusive access during snapshot creation for simplicity. Detailed
manifest/generation encoding is a required M7 ADR before implementation. Crash
tests must cover every publication boundary and orphaned temporary files.

Implemented format/publication decisions are in [ADR 003](../adr/003-snapshot-publication.md).
`PersistentDatabase::snapshot()` captures full history in a synchronized unique
temporary sibling, validates it, then replaces `<wal>.snapshot`. Full WAL is kept.
Open checks every overlapping event for exact agreement and replays the suffix
once. Snapshot corruption is refused, even when WAL alone is valid. The temporary
file is ignored during ordinary opening and preserved after interrupted publication.
Never delete the only recoverable copy. WAL events already covered by a snapshot
are validated against its head and skipped by revision, not reapplied. Gaps or
conflicting revisions are errors. Loading twice must give identical queries.

## Concurrency plan

M9 introduces one database-level shared mutex: shared lock for reads and exclusive
lock for mutations, snapshot and maintenance. No nested database lock acquisition;
public methods delegate to lock-free internal helpers under one owner lock.
The write lock covers revision assignment, WAL synchronization and publication.
Owned query results outlive the lock. This prioritizes correctness over throughput.
