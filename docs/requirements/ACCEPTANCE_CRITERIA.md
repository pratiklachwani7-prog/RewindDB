# Acceptance criteria

M14/N09 presentation check: README C++ exactly matches the compiled history demo;
real CLI output replays in an isolated owned fixture. `example.history` and
`portfolio.replay` supplement A01-A13 without changing their semantics.

These are behavioral gates, not claims that every feature exists.

| ID | Given / when / then | Requirements | Test/evidence |
|---|---|---|---|
| A01 | Empty store; GET/EXISTS/DELETE missing key; absence, false, absence, revision 0. | F02-F05 | `missing` |
| A02 | PUT binary key/value or empty value; GET returns exact bytes and revision 1. Returned copies cannot change stored state. | F01-F02, F04 | `put_get`, `bytes`, `owned` |
| A03 | PUT a, PUT b, update a, repeat a; revisions 1..4, latest a is revision 4, b remains revision 2. | F01, F05 | `revisions` |
| A04 | Delete live a; absent latest read, deletion consumes one revision; repeated delete consumes none; reinsert gets next revision. | F03-F05 | `erase` |
| A05 | Empty/oversized keys in every operation or oversized value; typed error, no mutation or revision consumption. Exact size limits accepted. | F06, N08 | `validation`, `limits` |
| A06 | Two independent stores; operations and revisions do not leak; new instance starts empty. | F05, N08 | `independent` |
| A07 | Events a=one@1, b=x@2, a=two@3, delete a@4, a=three@5; AT 0 missing, AT 2 one, AT 3 two, AT 4 missing, AT 5 three; AT 6 error. History contains events 1,3,4,5. | F07 | `tombstones`, `historical_lookup`, `history_puts`; verified Debug/Release |
| A08 | Persist committed writes, reopen twice; same latest/history and next revision N+1. | F08-F09 | `storage.contract`, `example.persistent`, `recovery.process_kill`; verified locally |
| A09 | Inject interruption at every frame boundary and byte position; only validated committed prefix recovered, corruption refused, recovery repeat stable. | F10, N03 | `storage.contract`, `recovery.process_kill`; verified locally |
| A10 | Snapshot and reopen with WAL suffix; retained GET AT/HISTORY answers match original; damaged snapshot rejected. | F11 | `storage.contract`, `recovery.process_kill`, `example.persistent`; verified locally |
| A11 | Bounded mixed threaded operations; unique ordered revisions and valid linearization; supported race detector qualification recorded separately. | F12 | `concurrency.contract`, hosted normal suites; TSan conditional on supported runtime |
| A12 | Full-retention maintenance leaves every historical answer unchanged; a future retention policy must explicitly report expiry rather than absence. | F13 | `maintenance.contract`, concurrent maintenance and process-kill checks; no retention floor introduced |
| A13 | Clean configure/build/CTest/example using documented commands succeeds with one build job. | N05, N07, N11 | M1-M2 evidence |

Revision overflow must be checked before mutation. Exhaustion of all uint64
revisions is not practically reachable in a bounded M3 public API test; review
the guard now and add an injected revision-source seam only when recovery needs it.

## M3 supplemental criteria and traceability

| Criterion | Public test | Verification |
|---|---|---|
| Single/multiple/identical PUT events are ordered and retained | `history_puts` | Debug/Release passed |
| Zero, pre-creation, exact, between-event and valid after-key-head lookup | `historical_lookup` | Debug/Release passed |
| Future boundary rejected even for a never-written key | `historical_lookup`, `history_validation` | Debug/Release passed |
| Tombstone, historical deletion gap, missing-delete no-op, recreation | `tombstones`, `history_binary` | Debug/Release passed |
| New read methods validate keys first; invalid operations preserve history/head | `history_validation` | Debug/Release passed |
| Binary data, empty PUT versus tombstone | `history_binary` | Debug/Release passed |
| Caller edits and later database changes cannot alter stored/returned history | `history_owned`, `history_puts` | Debug/Release passed |
| Bounded 64-version and 64-other-key growth retains earlier answers | `history_growth` | Debug/Release passed |
| One global boundary reconstructs multiple keys; instances stay independent | `historical_state` | Debug/Release passed |
| Exact input limits remain historically readable after deletion | `history_limits` | Debug/Release passed |

All nine original M2 tests remain registered and pass alongside the nine M3 cases.
See [M3 evidence and owner checklist](../verification/M3_VERSIONING.md). Verification
does not constitute formal owner acceptance.
