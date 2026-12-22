# M3 historical versioning: verification and owner acceptance checkpoint

Date: 2026-12-22. Baseline: clean `main` at `b01c9d5` with three existing commits.
Scope: explicitly authorized local M3 continuation, preserving M1-M2 behavior.
Status: **implemented, tested and locally verified; awaiting formal owner acceptance**.

## Implementation and architecture

- Owned per-key `vector<Version>` chains behind an unordered-map key index.
- `Version` fields: global revision, `VersionKind::put/tombstone`, owned binary value.
- Every successful PUT appends, including identical values; prior events stay intact.
- DELETE of a live key appends a tombstone; missing/repeated DELETE is a no-op.
- Recreation appends to the original chain without erasing prior tombstones/values.
- `get_at(key, r)` returns the last visible PUT at/before r, preserving its own
  revision. Zero/before-creation/no-event/tombstone means absence. Future global
  boundaries throw `invalid_revision`, even for a never-written key.
- `history(key)` returns oldest-first owned copies, including tombstones;
  missing history is empty. Reads do not mutate state or the global head.
- Current GET/EXISTS inspect the final event in O(1) after expected O(1) hash lookup.
  Historical search is O(log V) event comparisons; HISTORY copies O(V + value bytes).
  Hash/key/result byte costs and O(K) worst-case map lookup are documented.
- Total memory includes all retained keys/events/values; no silent retention or
  total-record-count cap is introduced. Per-input limits remain 1,024 key bytes,
  1 MiB value bytes, nonempty keys. Calls remain thread confined.
- C++ style follows `using namespace std;`, four-space indentation, attached braces.
  Header directive is scoped within `rewinddb`, outside callers' global namespace.

## Baseline and TDD evidence

Restored Debug suite: 9/9 passed and original example exited zero. After the style
change alone, strict-warning build and the same 9/9 passed again.

Each implementation behavior was tested separately before moving to the next:

| Slice | Observed RED from a compiled test | GREEN after minimum implementation |
|---|---|---|
| Owned immutable PUT history | `FAIL history_puts: first PUT must retain one event` | 10/10 passed after chain insertion/appending |
| Historical lookup and revision boundaries | `FAIL historical_lookup: GET AT is not implemented` | 11/11 passed after validation and upper_bound search |
| Tombstones/recreation/A07 | `FAIL tombstones: DELETE must append to the existing chain` | 12/12 passed after deletion became an appended event |

Each RED CTest invocation returned nonzero through RTK; builds and GREEN checks
returned zero. Six additional regression cases exercised invariants of those
implemented slices and passed; they are not claimed as separate RED cycles.
After refactoring shared tombstone-to-absence conversion, all 18 tests passed.

## Tests added

| Test name | Coverage |
|---|---|
| `history_puts` | Missing/single/multiple/identical writes, global gaps, immutable earlier result |
| `historical_lookup` | Zero/pre-creation/exact/between-event/after-key-head boundaries, missing keys and future errors |
| `tombstones` | Full A07 event table, historical deletion, missing delete, recreation, event order |
| `history_validation` | Key limits, key-before-revision error priority, future uint64 boundary, failure preserves history/head |
| `history_binary` | Binary key/value, empty PUT, deletion interval, empty recreation and nonaliasing prefix |
| `history_owned` | Input ownership, edits of returned values/kinds/revisions, lifetime across mutation and destruction |
| `history_growth` | 64 updates plus 64 other keys, old/middle/head reads, retained copied result |
| `historical_state` | One revision boundary across two keys and isolation between database objects |
| `history_limits` | Exact maximum key/value sizes remain accessible after deletion |

The original nine M2 test names and assertions remain registered (only namespace
style changed). No tests were removed, disabled or weakened.

## Build and verification commands

Commands below were invoked through `rtk proxy`, serially. All listed final checks
exited zero. Compiler/build tools are the existing local MinGW/CMake/Ninja setup;
about 2.37 GiB free RAM was measured before work. No packages were installed.

```powershell
rtk proxy cmake --build build --parallel 1
rtk proxy ctest --test-dir build --output-on-failure
rtk proxy .\build\rewinddb_example.exe
rtk proxy cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
rtk proxy cmake --build build-release --parallel 1
rtk proxy ctest --test-dir build-release --output-on-failure
rtk proxy .\build-release\rewinddb_example.exe
```

Debug: **18/18 passed**, zero failures. Release: **18/18 passed**, zero failures.
Strict compiler flags remain `-Wall -Wextra -Wpedantic -Werror`; no warnings were
reported. Release checks use exceptions, so NDEBUG does not disable assertions.
Both examples exit zero and show this checked historical session:

```text
PUT theme dark -> revision 1
PUT theme light -> revision 2
GET theme -> light @ 2
DELETE theme -> revision 3
EXISTS theme -> false
GET theme AT 1 -> dark @ 1
GET theme AT 3 -> absent
PUT theme blue -> revision 4
HISTORY theme:
  1 PUT dark
  2 PUT light
  3 DELETE
  4 PUT blue
In-memory history only: no restart persistence yet.
```

`python scripts/check_docs.py`: exit 0, 29 Markdown files, longest 229 lines, all
local file links resolve. Anchors/external URLs are not checked. `git diff --check`
is clean. A one-off comparison of the nine original M2 test function bodies
against `b01c9d5`, normalizing only `std::` qualification, passed with exact body
equality. All four C++ files contain the requested namespace directive.
No benchmark measurements or throughput claims are made.

Staged review: 24 task-related files; `git diff --cached --check` clean. No build
outputs or database files are tracked. A pattern-based staged scan found no
GitHub token/private-key markers; this is not a comprehensive secrets audit.

## Review and resource limitations

Direct review checks validation at all public key seams, strictly increasing
revisions, counter publication after mutation, no read-side mutation and owned
results. A new key is published only with a complete nonempty chain; failure
during allocation cannot leave an empty key. Vector growth uses nonthrowing
moves of ordinary owned standard strings, preserving logical state on failure.
The revision exhaustion guard remains before append and is unchanged in meaning.

Bounded tests exercise allocation/growth but do not inject allocator failure or
exhaust uint64 revisions. No sanitizer, cross-platform hosted run, independent
reviewer, concurrency, persistence or crash test is claimed. Total retained
history can grow until allocation fails; applications must account for that.

## Source, documentation and learning changes

Source: `include/rewinddb/database.hpp`, `src/database.cpp`,
`tests/database_tests.cpp`, `examples/basic.cpp`, and CTest registration in
`CMakeLists.txt`. No new runtime dependency or advanced storage module.

Documentation: README, AGENTS style, PROJECT_STATUS, HANDOVER, ROADMAP, SRS/scope,
acceptance criteria/matrix, existing master plan and test strategy, architecture,
API, data structures, versioning, ADR 002, security and this acceptance record.
Historical initial-delivery evidence is preserved unchanged.

Learning handbook adds four topics, each Not Started: append-only version chains
and logical immutability; tombstones/recreation; binary search/global historical
boundaries; namespace directives/C++ style. Existing related topics are updated
instead of duplicated. User learning progress is not inferred.

## Acceptance checklist

- [x] Reviewed design, API, semantics, existing checkpoint and continuation scope.
- [x] Immutable histories and globally ordered unique mutation revisions.
- [x] Historical reads at every required boundary, including future errors.
- [x] Tombstones, missing-delete no-op and recreation preserve earlier answers.
- [x] HISTORY order, binary/empty data and owned results verified.
- [x] Invalid inputs preserve state/history/head; original M2 behavior preserved.
- [x] Debug and Release suites/examples verified with strict warnings.
- [x] M4 serialization considerations reviewed without implementing persistence.
- [x] Final documentation checks and staged-file review.
- [ ] Formal owner acceptance of M1-M3 (not inferred from implementation authority).

M1 and M2 remain implemented/verified and awaiting formal owner acceptance, as
does M3. The new explicit M3 task authorizes this continuation without changing
those acceptance labels. The roadmap records that authorization separately.

## Git, publication and M4 readiness

Local branch: `main`; existing history preserved. The M3 implementation and
documentation form a conventional local commit; read `git log -1 --oneline`
for its exact SHA after delivery. No push or repository-creation retry is made.
The prior GitHub permission blocker and absence of hosted CI remain unresolved.

M4 is technically ready for a reviewed field-based codec slice after this owner
checkpoint and M4 authorization. Public records supply revision/kind/bytes; native
struct/container layout is not a file format. Per-key chains have revision gaps,
so the serializer/recovery design must order events globally across keys. Freeze
format/version/length/checksum behavior and write independent golden-byte tests
before adopting compatibility promises. Do not start WAL, recovery or snapshots.
