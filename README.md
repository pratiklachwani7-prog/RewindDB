# RewindDB

A C++20 key-value database engine being developed toward persistent, revisioned
time-travel queries. It implements its own core, without an underlying database.

**Current checkpoint:** tested in-memory PUT/GET/DELETE/EXISTS, historical reads,
immutable version history and deletion tombstones. M1-M3 are implemented and
locally verified; formal owner acceptance remains pending. Disk persistence,
recovery, snapshots, concurrency and an interactive CLI are planned milestones.
No production-readiness claim.

## Build locally

Requires a C++20 compiler and CMake >= 3.20; Ninja is recommended. No downloads,
containers or external runtime services are required. Serial builds suit low RAM.
In the user's environment, prefix shell commands with `rtk` as instructed.

```powershell
rtk proxy cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
rtk proxy cmake --build build --parallel 1
rtk proxy ctest --test-dir build --output-on-failure
rtk proxy .\build\rewinddb_example.exe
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
    CLIENT[Example / future CLI] --> API[Database API]
    API --> V[Hash index of owned per-key version chains]
    V -. M4-M6 .-> W[Persistent WAL and recovery]
    W -. M7 .-> S[History-preserving snapshots]
```

Revisions are global mutation counters, starting at one. Missing reads/deletes
return absence; empty values are valid. Binary keys/values are owned by the store.
Initial limits are 1,024 bytes per nonempty key and 1 MiB per value. Calls on one
database require one thread or external serialization. There is no network API,
authentication layer, encryption or durable storage in this checkpoint.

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
  [security](docs/security/SECURITY.md).
- Learning: [interview handbook](toLearn.md). Contributor rules: [AGENTS.md](AGENTS.md).

No benchmark results exist yet. Planned storage format and crash guarantees are
documented as design proposals, not tested implementation. No license grant has
been selected. Repository creation was blocked by GitHub token permissions;
M3 does not retry publication or infer any hosted CI result.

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
An empty PUT remains distinct from a tombstone. Restarting loses all data.

All C++ files use the requested `using namespace std;` style, with four-space
indentation and attached braces. In the public header, the directive stays inside
`namespace rewinddb` to avoid importing standard names into callers' global scope.
