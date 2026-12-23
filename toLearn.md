# RewindDB interview learning handbook

Topics are introduced by project work, not evidence that the user learned them.
All new topics start **Not Started**. Update learning status only with confirmation.

Index: [SDLC](#sdlc-and-traceability), [TDD](#public-api-tdd),
[CMake](#cmake-and-ctest), [ownership](#ownership-raii-and-value-semantics),
[hash tables](#hash-tables-and-complexity), [errors](#optional-results-and-exception-safety),
[revisions](#logical-revisions), [durability](#wal-and-durability-design),
[version chains](#append-only-version-chains-and-logical-immutability),
[tombstones](#tombstones-and-key-recreation),
[historical search](#binary-search-and-global-historical-boundaries),
[C++ namespace style](#namespace-directives-and-cpp-style).

Storage continuation: [serialization](#binary-serialization-endianness-and-crc32).
Native I/O: [WAL publication](#native-wal-ownership-and-commit-publication).
Recovery: [controlled crash recovery](#recovery-prefixes-and-explicit-tail-repair).
Checkpoints: [snapshot publication](#full-history-snapshots-and-atomic-replacement).
Measurement: [bounded benchmarking](#bounded-benchmarks-and-transparent-hash-lookup).
Concurrent access: [locking and lifetime](#shared-locks-linearizability-and-close).
Maintenance: [full-history compaction](#full-history-retention-and-redundant-checkpoints).
Developer interface: [safe command parsing](#bounded-cli-parsing-and-binary-representation).
Performance: [mixed throughput](#mixed-throughput-write-amplification-and-variability).
Automation: [CI gates](#continuous-integration-and-reproducible-quality-gates),
[sanitizer limits](#sanitizers-and-supported-runtime-probes).
Presentation: [executable documentation](#executable-documentation-and-evidence-based-claims).
Delivery: [relocatable packages](#relocatable-packages-and-candidate-acceptance).

## SDLC and traceability

- Category: Software engineering. Priority: HIGH. Status: Not Started.
- Explanation: define the observable problem, decide feasible solutions, plan
  verification, then implement and compare results to the original requirements.
- Why: a working demonstration alone cannot show which promises were met.
- RewindDB use: F01-F06 map to A01-A06 and public API test names.
- Details: separate implementation, verification and owner acceptance states.
  The [consolidated review](docs/verification/OWNER_ACCEPTANCE_REVIEW.md) records
  evidence limits and owner decisions separately from implementation authority.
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
  a candidate before appending; return independent value/history copies.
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
- RewindDB use: unordered_map from owned binary key to its vector of versions;
  the final event determines the latest state.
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
  M3 now retains append-only event chains and tombstones; older M2 kept only latest values.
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
- RewindDB use: M5-M7 now implement native WAL sync/replay and checkpoints in
  PersistentDatabase; Database remains the memory-only core/export API.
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

## Append-only version chains and logical immutability

- Category: Database engineering/data structures. Priority: HIGH. Status: Not Started.
- Explanation: keep a sequence of events for each key and append each update
  rather than editing the earlier event. A past value remains discoverable.
- Why: historical queries need the information overwrite-based storage discards.
- RewindDB use: `unordered_map<string, vector<Version>>` in Database; HISTORY
  returns a copied chain, never a mutable reference to stored events.
- Details: every chain is nonempty and strictly revision-sorted. Gaps are normal
  because other keys consume global revisions. Construct candidates before append
  and advance the head only after success. This is logical immutability, not
  structural sharing: vector reallocation can move records while preserving values.
- Trade-offs: contiguous vectors enable binary search and amortized O(1) append;
  a growing vector occasionally moves O(V) records. Full retained history costs memory.
- Common mistakes: overwriting the final value, publishing an empty chain before
  allocation succeeds, returning internal references, silently pruning old events.
- Interview questions: Why use a vector rather than a linked list? How can storage
  move while data is logically immutable? What exception guarantee does append need?
  How would structural sharing change the design?
- Files/resources: [header](include/rewinddb/database.hpp), [source](src/database.cpp),
  [structure/complexity](docs/architecture/DATA_STRUCTURES.md).

## Tombstones and key recreation

- Category: Database engineering. Priority: HIGH. Status: Not Started.
- Explanation: a tombstone is an event that says a key became absent at a revision;
  it does not erase the key's earlier values.
- Why: deleting a key must not destroy historical answers or turn an empty value
  into an ambiguous absence marker.
- RewindDB use: `VersionKind::tombstone`, an empty payload and a new revision.
  Current reads see absence; historical reads before the event still see data.
- Details: missing/tombstoned DELETE is a no-op. Recreation appends PUT to the same
  chain; an empty PUT has kind `put`, which distinguishes it from a tombstone.
- Trade-offs: retaining deleted keys consumes memory; freeing them blindly would
  break history. Future compaction needs an explicit retention contract.
- Common mistakes: removing the entire chain, using an empty string as deletion,
  consuming a revision for a missing delete, resetting history on recreation.
- Interview questions: Why retain a deleted key? How does an empty PUT differ from
  a tombstone? When may a tombstone be safely removed? What happens during recreation?
- Files/resources: [versioning](docs/architecture/VERSIONING.md),
  [tombstone tests](tests/database_tests.cpp), [M3 evidence](docs/verification/M3_VERSIONING.md).

## Binary search and global historical boundaries

- Category: Algorithms/database consistency. Priority: HIGH. Status: Not Started.
- Explanation: find the last key event no later than a requested global revision.
  `upper_bound` finds the first later event; its predecessor is the answer candidate.
- Why: a key may not change at every global revision, so exact-match search is wrong.
- RewindDB use: `get_at`, which validates keys and rejects future revisions before
  searching the selected vector. Zero and pre-creation boundaries return absence.
- Details: predecessor of begin does not exist; never decrement begin. Tombstone
  candidates mean absence. Return the original PUT revision, not the query boundary.
  One boundary can reconstruct multiple keys while later writes keep accumulating.
  This does not implement a concurrent snapshot object or on-disk snapshot.
- Trade-offs: O(log V) event comparisons versus a linear scan; returning owned
  bytes adds copy cost. Global numbering simplifies state boundaries but serializes writes.
- Common mistakes: clamping future revisions, checking only the key's head,
  treating revision numbers as timestamps, ignoring binary-search off-by-one cases.
- Interview questions: lower_bound versus upper_bound here? What is returned
  between two events? Why reject a future revision for a missing key? What is the
  difference between a logical state boundary and a durable snapshot file?
- Files/resources: [source](src/database.cpp), [historical API](docs/architecture/API_DESIGN.md),
  [acceptance table](docs/requirements/ACCEPTANCE_CRITERIA.md).

## Namespace directives and C++ style

- Category: C++/maintainability. Priority: MEDIUM. Status: Not Started.
- Explanation: `using namespace std;` allows standard names such as `string` and
  `vector` to be used without writing `std::` at each use.
- Why: the user requested this familiar style for reading and learning the code.
- RewindDB use: directives after includes in `.cpp` files; inside namespace
  `rewinddb` in the header, with consistent four-space indentation and attached braces.
- Details: directives affect name lookup; they do not move or redefine standard
  library types. Required standard headers must still be included explicitly.
- Trade-offs: shorter names can be easier to read but increase ambiguity when
  different namespaces define matching names. Limit the directive's scope in headers.
- Common mistakes: putting a global directive in a reusable header, assuming
  namespace directives replace includes, importing unrelated namespaces indiscriminately.
- Interview questions: What is namespace pollution? Directive versus using declaration?
  Why does header scope matter? When would explicit qualification resolve ambiguity?
- Files/resources: [public header](include/rewinddb/database.hpp),
  [API style decision](docs/architecture/API_DESIGN.md), [AGENTS](AGENTS.md).

## Binary serialization, endianness and CRC32

- Category: Systems/storage. Priority: HIGH. Status: Not Started.
- Explanation: encode explicit integers/lengths/bytes rather than native object
  memory; little-endian fixes byte order. CRC32 detects accidental byte damage.
- Why: another process must reconstruct exactly the same revisions and binary data.
- Used: [codec](src/storage.cpp), [format](docs/architecture/STORAGE_ENGINE.md).
- Details: bound lengths before allocation; check sequence/checksum/trailer;
  tombstones have an explicit operation kind. Export owns FILE via RAII and checks close.
- Trade-offs: full-history export sorts/copies events; explicit framing costs bytes.
- Mistakes: writing structs/pointers, trusting file lengths, treating CRC as
  authentication, equating fclose with power-loss durability.
- Interview questions: Why encode byte order? Why check lengths before allocation?
  What does CRC fail to guarantee? Why test independent golden bytes?
- Resources: [storage tests](tests/storage_tests.cpp),
  [milestone evidence](docs/verification/M4_M8_DELIVERY.md).

## Native WAL ownership and commit publication

- Category: OS/database. Priority: HIGH. Status: Not Started.
- Explanation: append a validated event, request native synchronization, then
  publish a fully prepared memory state. One process owns the writer handle.
- Why: acknowledging buffered memory or bytes before sync misstates durability.
- Used: [native adapter](src/native_file.cpp), [wrapper](src/persistent.cpp).
- Details: handle short writes, poison after I/O failure, replay on reopen. RAII
  releases locks after exceptions. An unacknowledged complete event may survive.
- Trade-offs: copying a full candidate simplifies no-fail publication but costs
  O(total history) work. Per-record sync adds latency; no group commit yet.
- Mistakes: assuming stream flush is fsync, retrying on a poisoned handle, allowing
  two writers, treating process-crash tests as power-loss proof.
- Interview questions: When is a write visible? Why prepare memory first? Why
  might a failed write appear after reopen? How do file locks outlive processes?
- Resources: [WAL design](docs/architecture/WAL_DESIGN.md),
  [fault tests](tests/storage_tests.cpp).

## Recovery prefixes and explicit tail repair

- Category: Database/testing. Priority: HIGH. Status: Not Started.
- Explanation: replay complete valid committed events; a short final frame is
  different from a complete record with bad metadata/checksum.
- Why: silently dropping damage can destroy historical evidence and state.
- Used: [recovery API](src/persistent.cpp), [process harness](scripts/crash_checks.py).
- Details: strict open preserves files; inspection reports a boundary; explicit
  repair first saves/syncs original bytes. Repeat recovery must not duplicate events.
- Trade-offs: strict refusal needs operator action but avoids guessing away data.
- Mistakes: auto-truncating all errors, ignoring bad interior frames, testing only
  graceful close, conflating process termination with physical power loss.
- Interview questions: What distinguishes a short tail? Why keep evidence? Why
  must replay be idempotent? What can SIGKILL/TerminateProcess tests establish?
- Resources: [recovery design](docs/architecture/RECOVERY.md),
  [worker](tests/crash_worker.cpp).

## Full-history snapshots and atomic replacement

- Category: Storage/OS. Priority: HIGH. Status: Not Started.
- Explanation: capture retained events in a validated checkpoint, write/sync a
  temporary sibling, then publish through one native replacement operation.
- Why: overwriting the active snapshot in place risks losing both old and new copies.
- Used: [snapshot codec](src/snapshot.cpp), [publication](src/persistent.cpp).
- Details: store head/floor/version, validate global checksum and WAL overlap;
  replay suffix once. Keep WAL until a separate safe retirement policy exists.
- Trade-offs: full history uses space; checking both files can slow opening.
  Capacity refusal is explicit, never a silent retention change.
- Mistakes: snapshotting latest values only, deleting WAL too soon, treating
  rename/file sync as a universal power-loss guarantee, loading conflicting histories.
- Interview questions: Why sync before replace? Why validate overlap? Why do
  tombstones belong in snapshots? What differs between a snapshot and compaction?
- Resources: [ADR 003](docs/adr/003-snapshot-publication.md),
  [recovery flow](docs/architecture/RECOVERY.md).

## Bounded benchmarks and transparent hash lookup

- Category: Performance/algorithms. Priority: HIGH. Status: Not Started.
- Explanation: measure a reproducible small workload before/after a targeted
  change; transparent hashing accepts string_view without making a lookup string.
- Why: complexity alone does not reveal allocation and native-sync costs.
- Used: [benchmark](benchmarks/bounded.cpp), [index](include/rewinddb/database.hpp).
- Details: three sequential Release trials, same 128-key/four-version workload,
  checked result checksum/file sizes; median per-operation times and peak process
  memory. Differential linear-event tests preserve all historical answers.
- Trade-offs: read-copy removal helps this workload; owned results still cost
  copies. Native sync/full candidate copies still cost writes. Snapshots can add I/O.
- Mistakes: comparing different datasets, timing Debug, treating three warm trials
  as universal guarantees, reporting process memory as engine-only heap.
- Interview questions: Why measure before optimizing? What makes a hash transparent?
  Why retain raw trials? Why can a snapshot make startup slower?
- Resources: [raw results/report](docs/benchmarks/M8_REPORT.md),
  [comparison script](scripts/compare_benchmarks.py).

## Shared locks, linearizability and close

- Category: Concurrency/C++. Priority: HIGH. Status: Not Started.
- Explanation: many readers share a lock; a writer excludes them while publishing
  one valid state. Linearizability gives each completed operation a serial position.
- Why: revisions, WAL order and history must agree when threads contend.
- Used: [Database](src/database.cpp), [PersistentDatabase](src/persistent.cpp).
- Details: wrapper lock precedes memory-state lock; copy results before releasing
  ownership. close waits for active calls; join threads before object destruction.
- Trade-offs: per-instance locks are simple but shared_mutex fairness is not
  guaranteed. Sync latency holds the writer lock. Test hooks need explicit reentry rules.
- Mistakes: nested public-lock acquisition, treating several calls as a transaction,
  destroying an object still in use, claiming race freedom from one stress run.
- Interview questions: Mutex versus shared_mutex? What is a linearization point?
  Why define lock order? Why can close be synchronized while destruction still needs joins?
- Resources: [contract](docs/architecture/CONCURRENCY.md),
  [bounded tests](tests/concurrency_tests.cpp).

## Full-history retention and redundant checkpoints

- Category: Storage/database. Priority: HIGH. Status: Not Started.
- Explanation: compaction may remove redundant representations, but an immutable
  historical mutation is still needed if every past revision must remain answerable.
- Why: latest-value-only compaction silently breaks a time-travel database.
- Used: [maintenance](src/persistent.cpp), [contract](docs/architecture/COMPACTION.md).
- Details: validate full WAL and checkpoint overlap, then remove only the optional
  duplicate checkpoint. Keep WAL/evidence unchanged; repeated maintenance is a no-op.
- Trade-offs: reclaims duplicate snapshot bytes but cannot shrink canonical history
  or promise faster recovery. Future retention needs explicit expiry semantics.
- Mistakes: dropping tombstones, equating fewer files with fewer retained events,
  deleting unknown temporary evidence, reporting directory size as canonical WAL size.
- Interview questions: Which records are actually redundant? When can tombstones
  be removed? Why validate before deletion? What survives interrupted maintenance?
- Resources: [tests](tests/maintenance_tests.cpp),
  [process-kill checks](scripts/crash_checks.py).

## Bounded CLI parsing and binary representation

- Category: C++/developer experience. Priority: HIGH. Status: Not Started.
- Explanation: tokenize one bounded command line, validate grammar/arity/types,
  then invoke the actual database API. Hex encoding represents arbitrary bytes.
- Why: shell execution and printable-text assumptions are unsafe database adapters.
- Used: [adapter](src/cli.cpp), [grammar](docs/architecture/CLI.md).
- Details: quoted/escaped tokens, from_chars uint64 overflow checks, bounded line
  draining, errors before success output, owned lifecycle and nonzero error exit.
- Trade-offs: explicit hex is verbose but unambiguous and terminal safe. No
  multiline token grammar, SQL parser or implicit repair is needed.
- Mistakes: printing success prefixes before validation, unbounded getline,
  passing input to a shell, echoing stored escape/control bytes as terminal commands.
- Interview questions: Why exact argument counts? Why from_chars? How encode an
  empty value versus a missing key? Why bound allocation before tokenization?
- Resources: [real transcript tests](scripts/cli_checks.py),
  [entry point](src/cli_main.cpp).

## Mixed throughput, write amplification and variability

- Category: Performance engineering. Priority: HIGH. Status: Not Started.
- Explanation: throughput counts completed operations per second; latency times
  individual work. A mixed workload needs its read/write proportions stated.
- Why: aggregate reads+writes cannot be presented as durable writes per second.
- Used: [M12 benchmark](benchmarks/bounded.cpp), [report](docs/benchmarks/M12_REPORT.md).
- Details: 2 readers/2 writers, barrier, bounded counts, native sync preserved;
  report min/median/max of trial means, process peak memory and bytes/event.
- Trade-offs: full-state candidate copying adds work as history grows; removing
  redundant snapshot bytes avoids history loss but cannot shrink canonical WAL.
- Mistakes: p95 from three means, ignoring thread startup, comparing different
  durability settings, attributing warm-cache phase differences to an optimization.
- Interview questions: Latency versus throughput? What is write amplification?
  Why report workload mix? How can locking limit scaling despite more threads?
- Resources: [raw trials](docs/benchmarks/M12_CURRENT.csv),
  [summary tool](scripts/summarize_benchmark.py).

## Continuous integration and reproducible quality gates

- Category: DevOps/testing. Priority: HIGH. Status: Not Started.
- Explanation: every pushed revision triggers controlled build/test jobs; results
  belong to the exact source SHA and environment, not merely the workflow file.
- Why: local Windows success did not expose prior MSVC/Linux portability warnings.
- Used: [workflow](.github/workflows/ci.yml), [policy](scripts/check_workflow.py).
- Details: pinned checkout, read-only token, no persisted credentials, full history
  for hygiene, Debug/Release platform matrix and explicit test failure propagation.
- Trade-offs: more coverage costs runner time; bounded fixtures/serial builds limit
  resources. Pattern scans detect known shapes, not every possible credential.
- Mistakes: claiming cross-platform success from configuration alone, weakening
  warnings, running PR-target code with secrets, assuming local and remote SHAs match.
- Interview questions: Why pin actions? Why least privilege? Why scan history?
  How do CI checks differ from formal acceptance and release approval?
- Resources: [CI documentation](docs/architecture/CI.md),
  [publication evidence](docs/verification/M9_M13_DELIVERY.md).

## Sanitizers and supported runtime probes

- Category: C++ correctness tools. Priority: HIGH. Status: Not Started.
- Explanation: compiler instrumentation detects classes of runtime memory/undefined
  behavior or data races, but needs a compatible compiler, runtime and address layout.
- Why: bounded tests can pass while undefined behavior or races remain hidden.
- Used: optional CMake address/thread modes and [TSan probe](scripts/probe_tsan.py).
- Details: ASan/UBSan runs full tests; TSan checks concurrent operations separately.
  A known race-free probe distinguishes recognized startup incompatibility from
  a real test failure. Never suppress unknown errors or change runner security settings.
- Trade-offs: instrumentation costs memory/time; unavailable runtime means deferred
  evidence, not success. A clean run covers executed paths, not a universal proof.
- Mistakes: mixing address/thread sanitizers, treating a skipped probe as a pass,
  hiding failures with continue-on-error, assuming MinGW matches Linux support.
- Interview questions: ASan versus UBSan versus TSan? Why use separate jobs?
  What can a clean run prove? Why retain unsupported-runtime diagnostics?
- Resources: [CMake](CMakeLists.txt), [CI contract](docs/architecture/CI.md).

## Executable documentation and evidence-based claims

- Category: Technical communication. Priority: HIGH. Status: Not Started.
- Explanation: runnable examples and recorded real sessions make public claims
  reviewable and expose documentation drift as a failing check.
- Why: a polished description can otherwise outlive the behavior it describes.
- RewindDB use: README matches the compiled history demo; isolated CLI replay
  compares captured output and verifies the checkpoint/WAL outcome.
- Details: record intentionally, review changes, then compare in ordinary CI.
  Link measured claims to raw trials, environment and disclosed limitations.
- Trade-offs: exact output is deliberately sensitive to user-visible grammar;
  unrelated internal refactors should not affect the public demonstration.
- Common mistakes: generating expected output during every test, inventing
  screenshots, treating a warm microbenchmark as production capacity.
- Interview questions: How do you detect snippet drift? Why separate recording
  from replay? Which evidence supports a durability claim?
- Resources: [portfolio](docs/portfolio/PORTFOLIO.md),
  [replay](scripts/verify_portfolio.py), [M14 report](docs/verification/M14_PORTFOLIO.md).

## Relocatable packages and candidate acceptance

- Category: Release engineering/CMake. Priority: HIGH. Status: Not Started.
- Explanation: exported targets carry include paths, language and dependencies;
  a separate consumer proves installation works without the source checkout.
- Why: successful in-tree compilation can hide missing installed headers/libraries
  and absolute paths that fail after moving the install prefix.
- RewindDB use: static targets, Threads discovery, exact-version metadata, owned
  install/relocate/consume/ZIP checks and manifest-constrained removal.
- Details: build compatibility version and candidate label have distinct purposes;
  repeatable build steps are not evidence of bit-identical binaries or signing.
  [Owner closure](docs/release/OWNER_DECISION.md) separates incomplete N08 evidence,
  engineering acceptance and optional public release; disclosure is not a waiver.
- Trade-offs: static archives simplify this preview but remain compiler/runtime/
  architecture dependent. An isolated removal check is not a system uninstaller.
- Common mistakes: exporting source paths, forgetting transitive dependencies,
  deleting unchecked manifest paths, equating a candidate with owner acceptance.
- Interview questions: BUILD_INTERFACE versus INSTALL_INTERFACE? Why consume from
  a moved prefix? How do you safely remove a staged install? Which gates precede
  a release? Does a green workflow select a license or authorize publication?
- Resources: [candidate ADR](docs/adr/004-experimental-candidate.md),
  [installation](docs/release/BUILD_AND_INSTALL.md), [check](scripts/check_install.py).
