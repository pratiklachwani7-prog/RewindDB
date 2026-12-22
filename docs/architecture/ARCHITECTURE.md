# Architecture

Baseline: M3 in-memory historical core. Disk/concurrency components remain planned.

```mermaid
flowchart TD
    E[Example now / CLI M11] --> API[Database API]
    API --> CORE[Hash index of append-only per-key version chains M3]
    CORE -. M4-M6 .-> WAL[Codec and WAL]
    WAL --> IO[Native file and sync adapter]
    SNAP[Snapshot manager M7] -.-> CORE
    REC[Recovery coordinator M6-M7] -.-> WAL
    REC -.-> SNAP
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

M3 has no persistence. Durable flow will insert append + OS sync before logical
publication; after a successful sync, an application failure requires reopening
through recovery rather than pretending the record did not commit.

## Boundaries

- `include/rewinddb/database.hpp`: public contracts and owned result types.
- `src/database.cpp`: validation, mutation sequencing, version index, binary search.
- `tests/database_tests.cpp`: public behavior, independent expected values.
- `examples/basic.cpp`: executable developer example.

No global state. A database object is noncopyable/nonmovable to keep identity and
future file ownership unambiguous. Results are copies. Destruction uses container
RAII. M3 operations are thread confined. See [API](API_DESIGN.md),
[storage](STORAGE_ENGINE.md), [versioning](VERSIONING.md),
[WAL](WAL_DESIGN.md) and [recovery](RECOVERY.md).
