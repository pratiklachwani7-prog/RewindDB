# Storage engine and proposed binary format

Status: v1 codec and explicit save/load implemented and verified in M4. The live persistent
store will use an append-only WAL as the authoritative history and reconstruct
an in-memory index by replay. Do not add a second authoritative data file before
there is a demonstrated need. Snapshots later accelerate opening.

## Format v1 (M4 golden-byte and malformed-input tests)

All integers unsigned little-endian; byte strings have explicit lengths and no
terminators or text encoding assumptions. Never write native structs or padding.

File header (16 bytes): magic `RWDBWAL1` (8), format version u32 (=1), header CRC32
u32 over the first 12 bytes. CRC32 means IEEE reflected polynomial 0xEDB88320,
initial state 0xFFFFFFFF, final XOR 0xFFFFFFFF. It detects accidental damage; it
does not authenticate a malicious file.

| Frame field | Bytes | Rule |
|---|---|---|
| Total length | 4 | Entire frame, minimum 34 (one key byte), maximum 33 + 1,024 + 1,048,576 |
| Type | 1 | 1=PUT, 2=DELETE |
| Revision | 8 | Strictly previous revision + 1 |
| Key length | 4 | 1..1,024 |
| Value length | 4 | 0..1,048,576; DELETE requires 0 |
| Key, value | variable | Exact byte counts |
| Frame CRC32 | 4 | Covers total length through final payload byte |
| Commit trailer | 8 | Bytes `RWCOMMIT` |

Lengths, checked arithmetic, opcode, bounds, sequential revision and checksum
must all validate before application. The commit trailer delimits a complete
record; durability additionally requires OS synchronization, not just a trailer.
Unknown versions/opcodes, contradictory lengths and checksum damage fail closed.
No unbounded allocation from a file-controlled length.

An incomplete final frame is distinguished from a complete invalid frame; exact
repair policy is in [RECOVERY.md](RECOVERY.md). Files are not cryptographically
authenticated or encrypted. Opening arbitrary attacker-controlled files is not a
supported trust claim. M4 adds byte-level golden fixtures, truncated-prefix and
endian golden tests exercise this representation. Native cross-platform execution
has not yet been observed in this local Windows session.

`Database::save(path)` exports all history in global revision order to a new file;
exclusive create refuses overwrite. `Database::load(path)` returns an owned new
database after strict validation. Failed exports preserve any partial file for
inspection. Normal close/reopen persistence is verified, not crash durability.
