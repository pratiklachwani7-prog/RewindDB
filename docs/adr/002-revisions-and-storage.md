# ADR 002: global revisions, append-only history and explicit durability

Date: 2026-12-21. Status: revision semantics adopted; disk format proposed for M4.

Choose one uint64 sequence per database rather than per-key revisions: a single
boundary reconstructs all keys consistently. DELETE of a missing key is a no-op;
identical PUT is a new event. M3 stores tombstones in per-key vectors and searches
with upper_bound. This avoids timestamp ambiguity and advanced tree structures.

Choose an append-only WAL as the first authoritative persistent representation.
Snapshots accelerate replay later. A separate data-file/WAL dual-write design
would add ordering problems without helping the initial bounded dataset.

Consequences: history grows until explicit retention/compaction; writes serialize;
recovery rebuilds indexes; native OS sync is needed for durability. CRC detects
accidental corruption, provides no security against tampering. Strict recovery
preserves damaged files by default. Disk framing must pass codec and fault tests
before compatibility guarantees apply.

## M3 implementation refinement: 2026-12-22

The authorized continuation implements the selected vectors behind the existing
Database API. Public `Version` records contain `revision`, explicit `VersionKind`
and owned string `value`; tombstone values are empty. This avoids conflating
deletion with empty PUT while keeping fields simple to encode later. Public
`history` returns copied vectors; `get_at` returns copied Entries.

No separate latest-value cache is needed: inspect the chain's last event in O(1).
Append candidates before advancing the head; new keys publish only complete
nonempty chains. Retain every prior event. Native object layout is not a format.
M4 must order events globally across per-key chains; no disk code is added now.
