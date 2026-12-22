# RewindDB portfolio guide

## Project description

RewindDB is an experimental educational C++20 key-value engine implementing its
own revision history, tombstones, native-synced WAL, strict recovery and snapshots.
It separates a volatile API from a persistent wrapper and a bounded local CLI.
This guide describes tested behavior, not production suitability or owner acceptance.

Resume-ready description:

> Built a C++20 historical key-value engine with revision queries, native WAL sync,
> strict replay, evidence-preserving tail repair and synchronized instance APIs;
> verified public behavior with bounded crash/concurrency tests and Windows/Linux
> CI, including Linux sanitizers, and documented measured performance trade-offs.

Evidence for each clause: [history](../verification/M3_VERSIONING.md),
[storage/recovery](../verification/M4_M8_DELIVERY.md),
[concurrency/CI](../verification/M9_M13_DELIVERY.md),
[measurement](../benchmarks/M12_REPORT.md). These are project outcomes; no claims
about independent ownership, user learning or production adoption are implied.

## Reproduce the examples

Run the [README build procedure](../../README.md) in Debug, then a separate Release
build. It executes all three C++ examples and the portfolio replay check. The
README's only C++ fence exactly matches the compiled [history example](../../examples/history.cpp).
`example.history` and `portfolio.replay` are CTest entries on both platforms.
The persistent C++ example and CLI check own temporary fixtures and remove them
on exit. No user database is opened, repaired or overwritten by these checks.

The CLI [input](CLI_INPUT.txt) and [captured stdout](CLI_OUTPUT.txt) are real files.
`verify_portfolio.py` launches the actual CLI in an owned temporary working
directory, checks exact recorded output, verifies WAL presence/checkpoint removal,
and runs the CLI reference example too. Replay uses a relative `portfolio.wal`
inside that directory, so captured output contains no machine-specific pathname.
CLI errors yield nonzero status; no shell is used inside the replay harness.

| Session action | Recorded result |
|---|---|
| PUT dark, PUT light | Revisions 1 and 2 |
| GET theme AT 1 | `VALUE hex:6461726b REV 1` (dark) |
| DELETE, GET AT 3 | Revision 3; NOT_FOUND |
| Reinsert blue, HISTORY | Revision 4; all four events including tombstone |
| SNAPSHOT, COMPACT | Snapshot published; accounted bytes 394 -> 181 |
| CLOSE, OPEN, current/historical GET | Head 4, blue current, dark at revision 1 |

The 213 reclaimed bytes in this small demo belong to a redundant snapshot. The
181-byte WAL retains every event; this is not history compression. Values are
hex-encoded to keep control bytes from acting on terminals. Regenerate output
only intentionally with `verify_portfolio.py <cli-path> --record`, review its diff,
then replay without `--record`. CI always compares, never regenerates evidence.

## Explain the design in an interview

[Architecture](../architecture/ARCHITECTURE.md) and [README flow](../../README.md)
show the boundaries. Reads take shared instance locks and return owned copies.
Persistent writes hold the exclusive lock, allocate a complete candidate, append
one checked frame, request native sync, then swap the candidate into visibility.
That avoids allocation after a successful sync but costs O(total retained state)
copying per mutation. Independent instances have independent revision sequences.

On open, validate the optional full-history checkpoint and its overlap with the
entire retained WAL, then apply the suffix once. The WAL remains authoritative.
Damaged complete records are refused. Short-tail repair is explicit and saves
original evidence before truncating. A complete unacknowledged write may replay;
there is no exactly-once client retry guarantee. Snapshot publication tests cover
owned process interruption, not sudden power removal from physical hardware.

## Measurement and trust boundaries

[M8](../benchmarks/M8_REPORT.md) and [M12](../benchmarks/M12_REPORT.md) contain raw
trial links, toolchain/machine context and workload sizes. Warm bounded measurements
do not certify large/cold performance. Snapshots have no established startup
speedup; compact() removes only the duplicate checkpoint. No retention is enabled.

[Security](../security/SECURITY.md) and [owner review](../verification/OWNER_ACCEPTANCE_REVIEW.md)
list unresolved qualification. CRC detects accidental damage, not malicious
authentication. There is no network service or encryption. Native sync requests
do not certify power-loss or OneDrive namespace behavior. Total history is not
capped, and destruction requires callers joined. No release or license grant is
implied by the public repository or this portfolio description.
