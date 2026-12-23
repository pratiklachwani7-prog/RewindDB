# RewindDB

A C++20 historical key-value engine built without an underlying database. PUT and
DELETE events receive global revisions; callers can read an earlier value or
inspect its immutable history. This is an **experimental educational project**.
Formal owner acceptance is pending; no release or license grant has been selected.

Current checkpoint: M1-M14 verified; M15 candidate engineering local/hosted checks
passed on `ce0f95a` ([six-job run](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51151916771)).
Formal closure remains blocked on owner decisions and unresolved N08 failure-path evidence.
M14 and conditional M15 candidate engineering authorized; all owner acceptance pending. No Release, tag, asset or license approval.
[Status](PROJECT_STATUS.md), [owner review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md),
[final-phase plan](docs/plans/FINAL_PHASE_PLAN.md), [latest evidence](docs/verification/M15_CANDIDATE.md).

## Implemented capabilities

| Capability | Contract and evidence |
|---|---|
| Binary keys/values, validation, owned results | [API](docs/architecture/API_DESIGN.md), [core tests](docs/verification/INITIAL_CORE.md) |
| GET AT, HISTORY, tombstones/reinsertion | [Versioning](docs/architecture/VERSIONING.md), [M3 evidence](docs/verification/M3_VERSIONING.md) |
| Native-synced WAL, strict replay, explicit tail repair | [WAL](docs/architecture/WAL_DESIGN.md), [recovery](docs/architecture/RECOVERY.md), [fault tests](docs/verification/M4_M8_DELIVERY.md) |
| Validated full-history snapshots | [Snapshot decision](docs/adr/003-snapshot-publication.md); full WAL retained, 64 MiB checkpoint capacity |
| Synchronized public instance operations | [Concurrency/lifetime](docs/architecture/CONCURRENCY.md), [M9-M13 evidence](docs/verification/M9_M13_DELIVERY.md) |
| Redundant-checkpoint reclamation | [Maintenance](docs/architecture/COMPACTION.md); canonical WAL unchanged, no pruning |
| Real local CLI with encoded binary output | [Grammar](docs/architecture/CLI.md), [recorded session](docs/portfolio/PORTFOLIO.md) |

## Build and verify

Requires CMake >= 3.20, a C++20 compiler, and installed Python for full tests.
Ninja is optional. No downloaded dependencies, containers or server are required.
Builds are serial. Library/CLI runtime does not require Python. In this workspace,
prefix shell commands with `rtk proxy` as required by AGENTS.md.

```powershell
rtk proxy cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
rtk proxy cmake --build build --parallel 1
rtk proxy ctest --test-dir build --output-on-failure
rtk proxy .\build\rewinddb_example.exe
rtk proxy .\build\rewinddb_history_example.exe
rtk proxy .\build\rewinddb_persistent_example.exe
rtk proxy python scripts/verify_portfolio.py build/rewinddb_cli.exe
rtk proxy python scripts/check_docs.py
```

For Release repeat in `build-release` with `-DCMAKE_BUILD_TYPE=Release`.
Linux executable paths are `./build/rewinddb_example`,
`./build/rewinddb_history_example`, `./build/rewinddb_persistent_example` and
`build/rewinddb_cli`; omit `rtk proxy` if RTK is not installed. Visual Studio uses
`--config Debug`, CTest `-C Debug` and executables under `build/Debug/`, likewise
for Release. [Full procedure and reproducible demos](docs/portfolio/PORTFOLIO.md).

## Historical API example

This exact snippet is compiled as `rewinddb_history_example`; replay checks its
agreement with [the source](examples/history.cpp). Release builds retain checks.

```cpp
#include "rewinddb/database.hpp"

#include <iostream>

using namespace std;

int main() {
    rewinddb::Database db;
    const auto first = db.put("theme", "dark");
    const auto second = db.put("theme", "light");
    const auto deleted = db.erase("theme");
    const auto old = db.get_at("theme", first);
    const auto events = db.history("theme");
    if (first != 1 || second != 2 || !deleted || *deleted != 3 ||
        !old || old->value != "dark" || db.get_at("theme", 3) ||
        events.size() != 3 || events.back().kind != rewinddb::VersionKind::tombstone) {
        return 1;
    }
    cout << "theme AT 1 = " << old->value << "; history events = " << events.size() << '\n';
}
```

Expected output: `theme AT 1 = dark; history events = 3`.
[Full memory example](examples/basic.cpp) adds reinsertion and prints history.
[Persistent example](examples/persistent.cpp) owns a temporary fixture and checks
native WAL reopen at revision 5, including snapshot plus suffix history.

## Persistence and architecture

```mermaid
flowchart TD
    Client[CLI / C++ caller] --> Lock[Instance shared/exclusive lock]
    Lock --> Read[Read owned version-chain results]
    Lock --> Prepare[Writer: validate and prepare full candidate]
    Prepare --> Append[Append framed WAL event]
    Append --> Sync[Native file synchronization]
    Sync --> Publish[Publish candidate and acknowledge]
    Disk[Full retained WAL] --> Replay[Strict validation and replay on open]
    Checkpoint[Optional validated full-history snapshot] --> Replay
    Replay --> State[Reconstructed history plus WAL suffix]
    Maintenance[Exclusive maintenance] --> Remove[Remove redundant checkpoint only]
```

[Component/write flows](docs/architecture/ARCHITECTURE.md) distinguish volatile
`Database` from `PersistentDatabase`. Native sync precedes acknowledgement; this
is not physical power-loss certification. Default open refuses damaged/incomplete
data. Explicit tail repair preserves evidence before truncation. Failed persistent
handles require reopen; complete unacknowledged writes can reappear on replay.
There is no automatic repair or client retry deduplication.

## Measurements and qualification

[M12 raw trials/methodology](docs/benchmarks/M12_REPORT.md): the recorded Windows/
i7/GCC Release setup, three bounded warm trials, had median native PUT 1102.35 us
and DELETE 1067.56 us. Maintenance removed 82,480 redundant snapshot bytes,
leaving the 82,448-byte WAL unchanged. These dated observations are not production
targets, cold-start results or causal recovery-speed guarantees.
[M8 comparison](docs/benchmarks/M8_REPORT.md) records the index experiment.

Windows/MSVC and Ubuntu/GCC Debug/Release, Linux ASan/UBSan and executed TSan
concurrency evidence: [M9-M13 delivery](docs/verification/M9_M13_DELIVERY.md).
[Actions](https://github.com/pratiklachwani7-prog/RewindDB/actions) must match the
source SHA; green tests do not imply acceptance. [M14 report](docs/verification/M14_PORTFOLIO.md).

## Scope and limits

Keys: nonempty, at most 1,024 bytes; values: at most 1 MiB. Total history is
unbounded. Persistent writes clone full memory state before WAL I/O. Join users
before destruction; separate calls are not transactions. Snapshots have no
demonstrated startup speedup; maintenance does not shrink canonical history.
No network listener, SQL, replication, authentication, encryption or multi-key
transactions. [Security](docs/security/SECURITY.md) explains the trust boundary.

Hardware power cuts, allocator-failure injection, synthetic revision exhaustion,
large/cold capacity, OneDrive namespace durability and independent security audits
remain unperformed. [Owner review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md)
records decisions still needed. Public source availability implies no license grant.

## Engineering navigation

- Experimental candidate: [build/install](docs/release/BUILD_AND_INSTALL.md),
  [version policy](docs/release/VERSION_POLICY.md), [notes](docs/release/RELEASE_NOTES.md),
  [known limits](docs/release/KNOWN_LIMITATIONS.md), [final report](docs/release/FINAL_REPORT.md),
  [release acceptance matrix](docs/release/ACCEPTANCE_MATRIX.md).
- [Consolidated M1-M15 owner decision](docs/release/OWNER_DECISION.md), including
  N08 follow-up and explicit snapshot/maintenance scope.
- [Portfolio guide and real CLI session](docs/portfolio/PORTFOLIO.md).
- [Requirements](docs/requirements/SRS.md), [criteria](docs/requirements/ACCEPTANCE_CRITERIA.md), [scope](docs/requirements/SCOPE.md).
- [Architecture](docs/architecture/ARCHITECTURE.md), [API](docs/architecture/API_DESIGN.md), [data structures](docs/architecture/DATA_STRUCTURES.md).
- [Master plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md), [test strategy](docs/plans/TEST_STRATEGY.md), [acceptance matrix](docs/plans/ACCEPTANCE_MATRIX.md).
- [Status](PROJECT_STATUS.md), [roadmap](ROADMAP.md), [handover](HANDOVER.md), [learning handbook](toLearn.md), [contributor rules](AGENTS.md).

C++20 uses four-space indentation and `using namespace std;`; public headers keep
the directive inside the project namespace. No sibling project is modified.
