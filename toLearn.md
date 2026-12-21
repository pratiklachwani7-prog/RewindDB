# RewindDB interview learning handbook

Topics are introduced by project work, not evidence that the user learned them.
All new topics start **Not Started**. Update learning status only with confirmation.

Index: [SDLC](#sdlc-and-traceability), [TDD](#public-api-tdd),
[CMake](#cmake-and-ctest), [ownership](#ownership-raii-and-value-semantics),
[hash tables](#hash-tables-and-complexity), [errors](#optional-results-and-exception-safety),
[revisions](#logical-revisions), [durability](#wal-and-durability-design).

## SDLC and traceability

- Category: Software engineering. Priority: HIGH. Status: Not Started.
- Explanation: define the observable problem, decide feasible solutions, plan
  verification, then implement and compare results to the original requirements.
- Why: a working demonstration alone cannot show which promises were met.
- RewindDB use: F01-F06 map to A01-A06 and public API test names.
- Details: separate implementation, verification and owner acceptance states.
- Trade-off: documentation costs time; traceable concise documents reduce rework.
- Common mistakes: claiming all milestones complete because one test passes;
  duplicating status across many incompatible trackers.
- Interview questions: How do requirements differ from tests? What makes an
  acceptance criterion measurable? Why separate verified and accepted?
- Files/resources: [SRS](docs/requirements/SRS.md),
  [acceptance matrix](docs/plans/ACCEPTANCE_MATRIX.md).

## Public API TDD

- Category: Software engineering/testing. Priority: HIGH. Status: Not Started.
- Explanation: demonstrate a missing behavior with a failing test, implement it,
  then improve code while preserving all passing behaviors.
- Why: the failure proves that the test detects the capability being introduced.
- RewindDB use: each operation is tested through `Database`, never map internals.
- Details: CTest executes a named behavior; exceptions keep checks active in Release.
- Trade-off: a tiny custom harness avoids downloads but lacks rich framework tools.
- Common mistakes: writing all tests after code, using disabled Release assertions,
  reproducing implementation calculations as expected results, overmocking.
- Interview questions: What is RED evidence? Why test a public seam? What is a
  tautological test? How can a passing test hide a broken runner?
- Files/resources: [tests](tests/database_tests.cpp),
  [strategy](docs/plans/TEST_STRATEGY.md), [evidence](docs/verification/INITIAL_CORE.md).

## CMake and CTest

- Category: Build engineering. Priority: HIGH. Status: Not Started.
- Explanation: CMake describes targets and dependencies; a generator creates the
  native build. CTest registers commands and collects exit statuses.
- Why: reproducible compilation and testing should not depend on one IDE.
- RewindDB use: library, example and test targets with public include directories.
- Details: `cxx_std_20` propagates to consumers; warnings apply per owned target;
  Ninja uses one configuration per directory, Visual Studio uses `--config`.
- Trade-off: configuration machinery adds concepts but avoids hand-written compiler
  commands and accidental missing flags.
- Common mistakes: running stale executables, confusing configure with build,
  oversubscribing RAM with parallel compilation.
- Interview questions: Configure versus compile? PUBLIC versus PRIVATE target
  properties? Why separate Debug and Release verification?
- Files/resources: [CMakeLists](CMakeLists.txt), [CI](.github/workflows/ci.yml).

## Ownership, RAII and value semantics

- Category: C++/systems. Priority: HIGH. Status: Not Started.
- Explanation: owners control a resource's lifetime. RAII ties cleanup to object
  destruction; value semantics return independent owned data.
- Why: callers should not keep pointers into a map that later changes.
- RewindDB use: strings/map own bytes; `get` returns a copied `Entry`;
  `string_view` borrows only during the call. Database copying/moving is disabled.
- Details: embedded NUL is supported because string lengths are explicit. Prepare
  a candidate before publishing; swap owned string contents to replace safely.
- Trade-off: owned reads copy bytes; references would be faster but constrain lifetime.
- Common mistakes: retaining string_view, using C-string length for binary data,
  treating RAII as proof of logical exception safety.
- Interview questions: What does string_view own? When does a reference dangle?
  How does RAII differ from shared ownership? Why return a value copy here?
- Files/resources: [header](include/rewinddb/database.hpp), [source](src/database.cpp).

## Hash tables and complexity

- Category: Data structures. Priority: HIGH. Status: Not Started.
- Explanation: hashing chooses a bucket for a key; collisions require additional
  comparisons. It does not provide sorted key order.
- Why: current-value lookups are the dominant initial operation.
- RewindDB use: unordered_map from owned binary key to latest Entry.
- Details: expected O(1) entry lookup, worst O(K); hashing and copying still scale
  with byte length. Rehash can allocate and invalidate iterators.
- Trade-off: ordered maps provide O(log K) and ranges; hash maps suit no-scan M2.
- Common mistakes: calling every lookup strictly O(1), ignoring value-copy cost,
  adding B+ trees without a workload.
- Interview questions: What causes hash collisions? Why can worst-case lookup be
  linear? When choose map over unordered_map? How does rehash affect iterators?
- Files/resources: [comparison](docs/architecture/DATA_STRUCTURES.md).

## Optional results and exception safety

- Category: C++/API design. Priority: HIGH. Status: Not Started.
- Explanation: optional represents normal absence; exceptions represent invalid
  input or failures. Strong exception safety means failure leaves logical state unchanged.
- Why: an empty value must differ from a missing key, and rejected writes must not
  consume revisions.
- RewindDB use: `optional<Entry>`, `optional<Revision>`, typed ErrorCode.
- Details: validate first, allocate candidate before mutation, advance counter last;
  bad_alloc propagates. Checked overflow prevents unsigned wrap semantics leaking.
- Trade-off: exceptions simplify normal returns but require careful publish ordering.
- Common mistakes: using an empty string as absence, incrementing before allocation,
  catching and ignoring failures, comparing error message strings.
- Interview questions: Basic versus strong exception guarantee? Why optional for
  missing data? What happens if allocation fails between mutation steps?
- Files/resources: [API](docs/architecture/API_DESIGN.md), [source](src/database.cpp).

## Logical revisions

- Category: Database engineering. Priority: HIGH. Status: Not Started.
- Explanation: sequence numbers order changes without depending on wall-clock time.
- Why: a global boundary can later define one consistent historical database state.
- RewindDB use: uint64 counter advances for PUT and successful DELETE, not reads.
- Details: repeated identical PUT is a new revision; missing DELETE consumes none.
  M2 remembers latest values only; M3 adds immutable chains and tombstones.
- Trade-off: global sequencing simplifies snapshots but serializes mutation ordering.
- Common mistakes: comparing revisions from separate databases, treating counters as
  timestamps, claiming history exists merely because values have revision fields.
- Interview questions: Global versus per-key revisions? Why use tombstones?
  What should GET AT return between two mutations? How handle revision exhaustion?
- Files/resources: [versioning](docs/architecture/VERSIONING.md).

## WAL and durability design

- Category: Database/operating systems. Priority: HIGH. Status: Not Started.
- Explanation: record the intended committed mutation on disk before exposing it
  as a durable result; replay valid records after a crash.
- Why: memory state and buffered streams can disappear on process or power failure.
- RewindDB use: design only in M4-M6; no file I/O in the current core.
- Details: complete framed bytes, native OS sync, then no-fail memory publication;
  validate lengths/checksum/revisions; distinguish damaged records from short tails.
- Trade-off: syncing each mutation costs latency; batching needs a separate contract.
- Common mistakes: equating stream flush with durability, treating CRC as
  authentication, discarding damaged records silently, claiming power-loss proof
  from a successful reopen test.
- Interview questions: Why write ahead? Process crash versus power loss? What does
  fsync promise? Can an unacknowledged write appear after recovery?
- Files/resources: [WAL](docs/architecture/WAL_DESIGN.md),
  [format](docs/architecture/STORAGE_ENGINE.md), [recovery](docs/architecture/RECOVERY.md).
