# Data structures

| Structure | Lookup | Mutation | Ordering | Decision |
|---|---|---|---|---|
| unordered_map | average O(1), worst O(K) | average O(1) plus data copying | none | M2 latest-value index |
| ordered map | O(log K) | O(log K) | key sorted | defer until ordered scans justify cost |
| vector of events per key | O(log V) historical search | amortized O(1) append | revision sorted | M3 history |
| append-only encoded records | replay O(total bytes) | sequential append | global revision sorted | M4-M6 persistence |
| B+ tree / LSM | workload dependent | significant maintenance | supports ranges | unnecessary for first scope |

K is distinct indexed keys and V is retained versions for one key. Hashing and
copying cost O(key bytes + value bytes), so operation complexity is not independent
of input length. M2 memory is O(total live key/value bytes + K). M3 memory will
grow with retained history; that is explicit, not hidden by silent pruning.

Use `std::string` for owned binary bytes and `std::string_view` for borrowed input.
The M2 map uses an ordinary string lookup key (one bounded copy) rather than custom
hash/equality machinery. The caller may release input immediately after return.
Use `std::optional<Entry>` to distinguish absence from an empty stored value.

Construct a complete entry before map mutation. Existing-entry replacement uses
nonthrowing string swap after all allocations. For new keys, `emplace` either
inserts or throws with no logical change; the global counter advances last.
Deletion frees the entry and advances the counter only if the key existed.
