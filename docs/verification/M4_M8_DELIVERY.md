# M4-M8 local engineering evidence

2026-12-22 mission. Baseline `9141482`, main, clean. Publication excluded.
Formal owner acceptance of all milestones remains pending.

## M4: persistent storage

Implemented v1 IEEE CRC32/little-endian framed codec, bounded decoding, strict
validation and Database save/load. Export creates a new file exclusively and
never overwrites an existing target. Load reconstructs globally ordered history,
tombstones and next revision. Exports are explicit, not a live durable database.

Observed RED: IEEE CRC golden vector, then independent frame golden bytes failed
before their implementations. Independent golden vectors generated with Python
struct/zlib. Header CRC literal corrected against that independent generator.
Compile correction: ambiguous overloaded integer reader/writer split into a named
append helper. No final warnings accepted.

Tests: empty/missing files, no-overwrite, invalid parent, binary history, tombstone,
recreation/revision continuation, repeated load, every truncated byte position,
damaged fields/checksum/trailer, unsupported version, duplicate revisions and
impossible tombstone. Original 18 tests remain unchanged.

Debug and Release: 19/19 CTest registrations passed; examples exited zero in both
configurations. Strict warnings remain enabled; serial builds. Review: input
length checked before allocation; checked limits keep frame arithmetic bounded;
only fully validated sequential events are replayed. No crash durability claim.

Later milestone evidence is appended only after its own implementation/checks.
