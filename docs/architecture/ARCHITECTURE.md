# Architecture

Baseline: M8 local persistent historical core. Concurrency/compaction remain planned.

```mermaid
flowchart TD
    E[Examples now / CLI M11] --> API[Database / PersistentDatabase API]
    API --> CORE[Hash index of append-only per-key version chains M3]
    API --> WAL[Validated codec and native WAL]
    WAL --> IO[Native file and sync adapter]
    SNAP[Full-history checkpoint M7] --> CORE
    REC[Strict replay / explicit tail repair M6-M7] --> WAL
    REC --> SNAP
    LOCK[Database lock M9] -.-> API
    COMPACT[Compaction M10] -.-> SNAP
```

The API owns state and validates every input. Version management assigns logical
revisions; storage will serialize mutation records, never a C++ object image.
Recovery reconstructs the same logical events before accepting new operations.
Supporting modules are added when exercised by their milestone, avoiding empty
interfaces and speculative class hierarchies now.

## Write flow

```mermaid
flowchart LR
    A[Validate] --> B[Check revision capacity]
    B --> C[Construct owned candidate]
    C --> D[Append event or insert nonempty new chain]
    D --> E[Advance revision]
    E --> F[Return revision]
```

Database is memory-only or explicitly exported; PersistentDatabase prepares a full
candidate, appends + native-syncs, then swaps the ready candidate into visibility.
Failure after sync requires reopening through recovery rather than pretending
the record did not commit. Snapshot publication preserves the complete WAL.

## Boundaries

- `include/rewinddb/database.hpp`: public contracts and owned result types.
- `src/database.cpp`: validation, mutation sequencing, version index, binary search.
- `tests/database_tests.cpp`: public behavior, independent expected values.
- `examples/basic.cpp`: executable developer example.
- `src/storage.cpp`: framed codec, bounded validation, export/import.
- `src/native_file.cpp`: RAII process ownership, native append/sync/replace.
- `src/persistent.cpp`: publication, strict replay, inspection/repair, checkpoint lifecycle.
- `src/snapshot.cpp`: versioned full-history snapshot codec/integrity/capacity.
- `examples/persistent.cpp`: owned-temporary WAL/snapshot reopen session.

No global state. A database object is noncopyable/nonmovable to keep identity and
future file ownership unambiguous. Results are copies. Destruction uses container
RAII. M3 operations are thread confined. See [API](API_DESIGN.md),
[storage](STORAGE_ENGINE.md), [versioning](VERSIONING.md),
[WAL](WAL_DESIGN.md) and [recovery](RECOVERY.md).
