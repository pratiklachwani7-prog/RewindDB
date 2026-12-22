# RewindDB

Final mission checkpoint: [M1-M13 owner acceptance review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md)
and [proposed M14/M15 scope](docs/plans/FINAL_PHASE_PLAN.md). Formal acceptance and
final-phase implementation authorization remain pending; no release is certified.

<!-- CURRENT_CHECKPOINT -->
## Current continuation checkpoint

M1-M13 implemented and locally verified; formal owner acceptance pending. Debug/Release 26/26 registrations each. M9-M13 published; all implementation CI runs green, including ASan/UBSan and actual TSan concurrency.

Current authority: final acceptance review and verified normal source pushes; M14/M15 implementation awaits authorization. Public publication explicitly approved; no force push or visibility change.

Evidence: [M9-M13 report](docs/verification/M9_M13_DELIVERY.md). Next: owner review, then separately authorized M14/M15.
<!-- /CURRENT_CHECKPOINT -->

A C++20 key-value database engine being developed toward persistent, revisioned
time-travel queries. It implements its own core, without an underlying database.

**Current checkpoint:** M1-M13 implemented and locally verified; formal owner acceptance pending. Debug/Release 26/26 registrations each. M9-M13 published; all implementation CI runs green, including ASan/UBSan and actual TSan concurrency.

## Build locally

Extended bounded latency/throughput/storage evidence: [M12 report](docs/benchmarks/M12_REPORT.md).

CLI: run `build/rewinddb_cli.exe --interactive` on Windows (or the configuration
subdirectory for Visual Studio), `./build/rewinddb_cli --interactive` on Linux.
Batch transcripts omit --interactive. [Verified command grammar](docs/architecture/CLI.md).

Requires a C++20 compiler and CMake >= 3.20; Ninja is recommended. No downloads,
containers or external runtime services are required. Serial builds suit low RAM.
Full tests also use installed Python's standard library for process-kill checks;
the library itself has no Python runtime dependency.
In the user's environment, prefix shell commands with `rtk` as instructed.

```powershell
rtk proxy cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
rtk proxy cmake --build build --parallel 1
rtk proxy ctest --test-dir build --output-on-failure
rtk proxy .\build\rewinddb_example.exe
rtk proxy .\build\rewinddb_persistent_example.exe
rtk proxy python scripts/check_docs.py
```

On Linux, omit the environment-specific `rtk proxy` prefix if RTK is not installed
and run `./build/rewinddb_example`. With Visual Studio's multi-configuration
generator, pass `--config Debug` to the build, `-C Debug` to CTest, and run
`build/Debug/rewinddb_example.exe`. Use a separate `build-release` directory with
`-DCMAKE_BUILD_TYPE=Release` for single-configuration Release verification.

## Design

```mermaid
flowchart LR
    CLIENT[Examples and CLI] --> API[Database / PersistentDatabase API]
    API --> V[Hash index of owned per-key version chains]
    API --> W[Native WAL and strict recovery]
    W --> S[Validated full-history snapshots]
    S --> V
```

Revisions are global mutation counters, starting at one. Missing reads/deletes
return absence; empty values are valid. Binary keys/values are owned by the store.
Initial limits are 1,024 bytes per nonempty key and 1 MiB per value. Shared reader/exclusive writer locks synchronize calls; join users before destruction. There is no network API,
authentication layer or encryption. PersistentDatabase requests native file sync
before acknowledging mutations. Windows/MSVC and Ubuntu/GCC hosted checks are
recorded per pushed revision; physical power-loss certification is not claimed.
Full WAL is retained; Windows namespace/OneDrive durability has
not been certified. Snapshot capacity is explicitly limited to 64 MiB.

## Engineering navigation

- [Status](PROJECT_STATUS.md), [roadmap](ROADMAP.md), [handover](HANDOVER.md).
- Requirements: [SRS](docs/requirements/SRS.md), [scope](docs/requirements/SCOPE.md),
  [stories](docs/requirements/USER_STORIES.md),
  [acceptance criteria](docs/requirements/ACCEPTANCE_CRITERIA.md).
- Feasibility: [technical](docs/feasibility/TECHNICAL_FEASIBILITY.md),
  [stack](docs/feasibility/TECH_STACK.md), [risks](docs/feasibility/RISK_REGISTER.md).
- Architecture: [components](docs/architecture/ARCHITECTURE.md),
  [data structures](docs/architecture/DATA_STRUCTURES.md),
  [API](docs/architecture/API_DESIGN.md), [versioning](docs/architecture/VERSIONING.md),
  [storage](docs/architecture/STORAGE_ENGINE.md), [WAL](docs/architecture/WAL_DESIGN.md),
  [recovery](docs/architecture/RECOVERY.md).
- Decisions: [foundation](docs/adr/001-foundation.md),
  [revisions/storage](docs/adr/002-revisions-and-storage.md).
- Execution: [master plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md),
  [test strategy](docs/plans/TEST_STRATEGY.md),
  [acceptance matrix](docs/plans/ACCEPTANCE_MATRIX.md),
  [verification](docs/verification/INITIAL_CORE.md),
  [delivery report](docs/verification/INITIAL_DELIVERY.md),
  [M3 acceptance report](docs/verification/M3_VERSIONING.md),
  [M4-M8 consolidated report](docs/verification/M4_M8_DELIVERY.md),
  [M8 measured results](docs/benchmarks/M8_REPORT.md),
  [security](docs/security/SECURITY.md).
- Learning: [interview handbook](toLearn.md). Contributor rules: [AGENTS.md](AGENTS.md).

Bounded benchmark results and raw trials are linked above; they are not capacity
guarantees. No license grant has been selected. Repository creation was previously
blocked by token permissions. The current M9-M13 mission authorizes verified
publication, and the user explicitly approved PUBLIC visibility. Repository:
[pratiklachwani7-prog/RewindDB](https://github.com/pratiklachwani7-prog/RewindDB).
[Current verification and CI](docs/verification/M9_M13_DELIVERY.md).

The M13 implementation passed Windows/Ubuntu Debug/Release, the full Linux
ASan/UBSan suite and an actual TSan concurrency test. M14/M15 remain pending;
formal owner acceptance is separate from these verified implementation milestones.

## Working API example

```cpp
#include "rewinddb/database.hpp"

rewinddb::Database db;
auto first = db.put("theme", "dark"); // 1
auto second = db.put("theme", "light"); // 2, retains the original event
auto entry = db.get("theme"); // Entry{"light", 2}
auto deleted = db.erase("theme"); // 3
bool present = db.exists("theme"); // false
auto old = db.get_at("theme", 1); // Entry{"dark", 1}
auto absent = db.get_at("theme", 3); // nullopt: tombstone at 3
auto events = db.history("theme"); // PUT@1, PUT@2, tombstone@3
```

The runnable example also recreates the key at revision 4 and prints its history.
It exits nonzero if results differ. `get_at(key, r)` uses the last event at or
before r; r=0 is empty, and r above the database head throws `invalid_revision`,
including for missing keys. History returns owned copies in oldest-first order.
An empty PUT remains distinct from a tombstone. Database is volatile unless
explicitly saved/loaded; PersistentDatabase records live mutations in its WAL.

## Persistent usage

```cpp
#include "rewinddb/persistent.hpp"

// Parent directory must exist. Process ownership is exclusive; instance calls are synchronized.
{
    rewinddb::PersistentDatabase db("example.wal");
    auto revision = db.put("theme", "dark");
    db.snapshot(); // Full history, WAL retained.
}
rewinddb::PersistentDatabase reopened("example.wal");
auto value = reopened.get_at("theme", 1);
```

The persistent example owns a temporary fixture and demonstrates reopen/history/
snapshot suffix without altering user databases. Default open refuses incomplete
tails or corrupt records. `inspect(path)` reports WAL prefix health; explicit
`repair_tail(path, evidence)` preserves original bytes before truncating a short
tail. Review [API contracts](docs/architecture/API_DESIGN.md) before using repair.
After I/O failure a handle is unusable until reopen; an unacknowledged complete
write may be present on disk. No multi-key transactions or retry deduplication.

All C++ files use the requested `using namespace std;` style, with four-space
indentation and attached braces. In the public header, the directive stays inside
`namespace rewinddb` to avoid importing standard names into callers' global scope.
