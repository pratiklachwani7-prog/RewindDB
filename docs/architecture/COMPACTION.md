# M10 full-history maintenance

All revision events are retained. Current WAL already stores each once, so no
safe canonical event reduction exists without a new encoding/retention design.
compact() instead reclaims the optional published checkpoint that duplicates
validated WAL history. It does not rewrite, truncate, rotate or delete the WAL.

Take the persistent exclusive lock, verify disk WAL equals all active history,
validate any snapshot and its exact overlap, then remove only that checkpoint.
The native writer ownership remains held throughout. Unknown files, temporary
snapshot evidence and repair backups are not touched. Before/after byte counts
include the authoritative WAL and optional checkpoint only, not every directory
file. Duration is measured by steady_clock. If no checkpoint exists, it is a no-op.

Interrupted deletion leaves either a valid checkpoint or none; both states can
rebuild from the unchanged full WAL. Corruption refuses maintenance and preserves
files. I/O failure poisons the handle until reopen. Not rewriting the WAL avoids
extra temporary WAL disk-space requirements; failed removal leaves WAL intact.

No retention cutoff, history_expired semantics, tombstone pruning or automatic
cleanup is introduced. Snapshot recreation restores the duplicate if wanted.
Measurements must not imply improved recovery without evidence; M12 measures it.
Namespace durability after removal depends on filesystem/OS, while retained WAL
keeps the complete history in either checkpoint-presence state.

Tests: empty/repeated maintenance; binary history and tombstone/recreation;
WAL byte-for-byte identity; reopen; corrupt checkpoint refusal; injected failures
and process termination before/after checkpoint removal; concurrent reader/writer/
snapshot/maintenance operation with bounded public-API invariants.
