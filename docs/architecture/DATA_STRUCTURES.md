# Data structures

| Structure | Lookup | Mutation | Ordering | Decision |
|---|---|---|---|---|
| unordered_map | average O(1), worst O(K) | average O(1) index cost | none across keys | M3 key-to-version-chain index |
| ordered map | O(log K) | O(log K) | key sorted | defer until ordered scans justify cost |
| vector of events per key | O(1) latest, O(log V) historical search | amortized O(1) append, worst O(V) event moves | revision sorted | M3 implemented history |
| append-only encoded records | replay O(total bytes) | sequential append | global revision sorted | M4-M6 persistence |
| B+ tree / LSM | workload dependent | significant maintenance | supports ranges | unnecessary for first scope |

K is keys ever successfully written, V is events retained for one key, and N is
total retained events. Hashing costs O(key bytes); copying a returned
value adds O(value bytes). These costs apply beyond the entry-count bounds above.
GET AT performs binary search within a chain and copies only the selected value.
HISTORY copies V records and all their value bytes. No iteration order across
unordered-map keys is promised.

M8 uses transparent string_view hashing/equality: read lookups borrow the input
without allocating a temporary string. New keys still acquire owned storage.
Per-key vector and binary-search semantics are unchanged. A linear reference-event
scan is compared against all historical boundaries after snapshot/suffix rebuild.
See [measurements](../benchmarks/M8_REPORT.md).

The persistent wrapper prepares a full copied candidate before each mutation,
adding O(total retained bytes/events) work and temporary memory beyond in-memory
append cost. This is intentional exception-safety simplicity, not a scalability
claim. Snapshot creation copies/sorts events; open validates full WAL and snapshot.

Memory is O(K + N + retained key/value bytes), including values before deletions.
The per-input key/value limits are unchanged; total record count and retained
history are not bounded. There is no automatic history pruning. Tombstones keep
keys indexed; an empty chain is never published.

Owned `string` stores binary data; `string_view` borrows inputs only during each
call. `optional<Entry>` distinguishes absence from a present empty string.
Each `Version` has revision, explicit kind and owned string. Stored records are
logically immutable (append-only), not a structurally shared functional data type.

Construct a complete candidate before mutation. Existing chains append a moved
record; vector growth uses nonthrowing moves of ordinary standard strings. For a
new key, construct a nonempty local chain, then emplace the key/chain together.
Allocation failure must not leave a half-created key or advance the counter.
DELETE appends a tombstone only if the final event is live. Advance the global
revision only after successful append/insertion. Overflow is checked first.
