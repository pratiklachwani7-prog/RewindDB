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
