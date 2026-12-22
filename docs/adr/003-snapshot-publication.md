# ADR 003: full-history snapshot publication

2026-12-22. Adopted for authorized M7 local scope. M6 evidence reviewed.

Use a single checkpoint next to the WAL: `<wal>.snapshot`. Do not rotate, delete
or rewrite WAL during M7. Snapshot is an acceleration hint with full retained
history, not a second independent source that permits missing/conflicting WAL.

Format v1: magic `RWDBSNP1` (8 bytes), version u32 little-endian (1), head u64,
retention floor u64 (0), embedded complete v1 WAL bytes, then IEEE CRC32 u32 over
all preceding snapshot bytes. Minimum 48 bytes. Bound snapshot files/encoding to
64 MiB for this lightweight implementation; reject larger snapshots explicitly,
never prune history. No native structs are serialized.

Write an exclusively created unique temporary sibling, validate its bytes,
synchronize, close it, and replace checkpoint through MoveFileExW with replace/
write-through on Windows or rename + parent directory fsync on POSIX. Retain
orphan temporaries after failures, ignore them at open. No automatic data cleanup.
Hooks bracket replacement for deterministic failures and real process kills.

Open validates snapshot checksum/version/head/floor, then every WAL record and
all overlapping key/revision/kind/value fields. Reject conflicts, truncated or
corrupt snapshots even if WAL alone could recover; do not silently choose data.
Rebuild snapshot state then apply the WAL suffix once. An empty snapshot is valid.

This conservative plan retains correctness and simplifies rollback reasoning.
Reading both complete files can increase startup I/O; M8 measures actual cost.
No concurrency is added: snapshot requires existing thread confinement and writer
ownership. OS sync/replacement is not physical power-loss certification, especially
for directory-entry persistence on Windows/OneDrive. Formal owner acceptance pending.
