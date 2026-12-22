# M11 command-line interface

Build/run `rewinddb_cli --interactive` for prompts, or pipe a transcript into
`rewinddb_cli` for batch mode. --help prints grammar. The adapter calls the real
PersistentDatabase; no separate simulated database exists.

| Command | Contract |
|---|---|
| OPEN path | Open/create WAL through engine validation; parent must exist. CLOSE current database first. Existing non-database files are refused unchanged. |
| PUT key value | Return REV n after native-synced mutation. |
| GET key | VALUE hex:... REV n, or NOT_FOUND. |
| GET key AT revision | Same result at the validated global boundary. |
| DELETE key | Deletion REV n, or NOT_FOUND for no-op. |
| EXISTS key | TRUE/FALSE, empty PUT is present. |
| HISTORY key | HISTORY count followed by ascending PUT n hex:... or DELETE n events. |
| SNAPSHOT | Publish full history checkpoint, print SNAPSHOT OK. |
| COMPACT | Reclaim redundant checkpoint, print STORAGE before -> after bytes. |
| INFO | Current global REV n. |
| CLOSE | Coordinated close and release writer ownership. |
| HELP / EXIT | Grammar / end session. EOF also closes ownership. |

Commands and AT are case-insensitive. Exact argument counts required. Revision
is an unsigned decimal uint64, parsed fully with overflow checking. No shell
execution, implicit repair, or arbitrary existing-file overwrite.

Tokens are separated by whitespace. Double quotes preserve spaces/empty values;
inside quotes, backslash escapes a quote or another backslash. Other backslashes
are literal, permitting ordinary Windows paths. Quoted closing delimiter must be
followed by whitespace/end. Quote escaping matters for UNC/trailing-backslash paths.

Key/value tokens beginning with `hex:` decode pairs of hexadecimal digits. Empty
hex payload is valid for values, never keys. Literal text beginning with hex:
must itself be hex encoded. Filenames are quoted text, not hex decoded. Output
values always use hex, preventing stored control bytes from acting on terminals.
Error control/non-ASCII bytes are escaped too. No multiline token syntax.

Input capacity is 2*max_value_bytes + 2*max_key_bytes + 512 bytes per line. Oversized
lines are drained without further allocation, reported, then the session resumes.
Token count is bounded. Keys/values retain engine limits after decoding.

Any command error prints one ERROR response, leaves valid state intact where the
engine contract permits, continues the session and makes final exit code 1.
Success/normal EXIT/EOF returns 0; invalid executable flags return 2. I/O-poisoned
handles still require close/reopen. No guarantee of client retry deduplication.

Verified example (run in an owned test directory):

```text
OPEN "example.wal"
PUT "a key" "one value"
GET "a key" AT 1
PUT hex:610062 hex:0076
GET hex:610062
SNAPSHOT
COMPACT
CLOSE
OPEN "example.wal"
INFO
EXIT
```

Tests verify actual output including `VALUE hex:6f6e652076616c7565 REV 1`,
`VALUE hex:0076 REV 2`, and reopened head. [Transcript tests](../../scripts/cli_checks.py).
