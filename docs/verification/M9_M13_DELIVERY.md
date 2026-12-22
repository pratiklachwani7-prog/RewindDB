# M9-M13 engineering and publication evidence

Baseline: main `38a15c5`, clean, origin correct. Remote main already matched the
baseline before this execution. Repository ownership verified as pratiklachwani7-prog.
Visibility PUBLIC; user explicitly approved public publication in response to the
visibility question. No visibility change performed. Initial secret-pattern scan:
156 unique historical blobs and 59 tracked blobs, zero findings. Pattern scans
are basic hygiene, not exhaustive secret certification; matched values are never logged.

Formal owner acceptance of M1 onward remains pending, independently of authorization.
Focused sequential plan: [M9-M13](../plans/M9_M13_EXECUTION.md).

## M9 concurrency

RED: compiled lifecycle test failed `coordinated close not implemented`. A temporary
missing current_revision definition was a link error, corrected before the actual
behavioral RED. Added shared/exclusive synchronization, consistent publication,
callback read ownership/reentry protection and coordinated idempotent close.
Tests are bounded by barriers/promises rather than sleep-based scheduling guesses.
Debug: 22/22 passed; Release verification recorded after completion below.
Release also passed 22/22; both examples passed in both configurations. Initial
hosted baseline run 51131207038 failed on MSVC _wfopen deprecation and Linux
GCC attributed fclose-pointer warnings. Focused fix uses _wfopen_s only on MSVC
and a named RAII closer everywhere, without weakening warnings or tests.
TSan unsupported locally; no race-freedom certification inferred from bounded tests.
See [contract](../architecture/CONCURRENCY.md).

M9 published `edb463b`; remote SHA matched. Hosted run 51133100190 completed
successfully on Windows/MSVC and Ubuntu/GCC, Debug and Release (all four jobs).

## M10 full-history maintenance

RED: compiled test failed `full-history maintenance not implemented`.
compact() checks disk WAL against active retained history, validates snapshot
overlap, and removes only that redundant optional checkpoint. WAL bytes stay
unchanged. Returns measured before/after sizes/duration. No retention policy or
canonical WAL shrinking is claimed. [Contract](../architecture/COMPACTION.md).
Full verification and publication recorded below after execution.
Debug and Release: 23/23 registrations, both examples in both configurations.
Tests preserve exact WAL bytes/all historical answers, cover repeated/empty
maintenance, corrupt checkpoint refusal, injected removal failures, concurrent
maintenance and process kills before/after removal. Size/duration measured by API;
bounded comparative recovery measurements follow in M12. No full-history pruning.

M10 published `42e4589`; remote SHA matched. Hosted run 51134108120 passed all
four Windows/Ubuntu Debug/Release jobs.

## M11 CLI

RED: real executable transcript produced no required output before adapter
implementation. Further invalid-hex transcript exposed `REV ERROR ...` partial
output; mutation/revision validation now completes before printing REV responses.
Real engine supports OPEN/CLOSE, quoted/binary PUT/GET/history, DELETE/EXISTS,
SNAPSHOT/COMPACT/INFO, HELP/EXIT. Parser never invokes a shell, bounds token/line
allocation, checks full uint64 revision syntax and emits stored bytes as hex.
Tests include space paths, escapes, empty/binary values, historical deletion,
reopening, malformed arity/quotes/hex/numbers, oversized lines, interactive mode,
EOF and preserving an existing unrelated file. [Grammar](../architecture/CLI.md).
Debug/Release each passed 24/24, and both examples passed in both builds.

M11 published `b9f6333`, remote SHA matched. Hosted run recorded in the next
checkpoint after completion.

## M12 performance evidence

Extended the existing optional benchmark for DELETE, 2-reader/2-writer mixed
throughput, maintenance time/size/reopen and bytes/event. Three sequential fresh
Release processes produced [raw measurements](../benchmarks/M12_CURRENT.csv) and
[min/median/max report](../benchmarks/M12_REPORT.md). Dataset checksums, WAL/snapshot
sizes and retained history match across runs. No artificial timing thresholds or
invented percentiles. Original M8 evidence preserved; no M12 engine optimization.
Warm-cache ordered phases limit causality; repeated same-WAL open variation is
explicitly disclosed rather than claimed as compaction speedup. Sync remains on.
Debug/Release 24/24 and both examples passed; M12 published `0a9f012`, remote SHA
matched. Hosted run 51136260470 passed all four platform/configuration jobs.

## M13 automated testing/CI

Policy RED: existing workflow lacked fetch-depth:0 for historical hygiene. Updated
workflow passes local policy, uses read-only permission/pinned checkout, builds
benchmark code, and adds document/history checks plus Linux ASan/UBSan and conditional
TSan. No tests, warnings or security protections disabled. Instrumentation flags
are optional/explicit CMake settings, propagated to library and consumers.
TSan startup support is probed separately; a recognized unsupported runtime is
reported as deferred rather than falsely called a clean test. [CI contract](../architecture/CI.md).
Hosted verification remains pending until the exact-SHA run completes.

### Observed M13 hosted qualification

Implementation commit `7bbce3d9e646bac34f9deeb0750e29cd87af816a` was pushed normally;
local/remote main matched. [Run 51139047192](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51139047192)
completed successfully in all six jobs: Windows/MSVC Debug/Release, Ubuntu/GCC
Debug/Release, address-undefined, and thread-sanitizer.

ASan/UBSan full suite: 26/26 passed. TSan startup probe printed supported=true;
the instrumented concurrency target built and its test passed 1/1. It was not
skipped/deferred. This qualifies executed paths, not universal race-freedom proof.
Local final Debug/Release suites: 26/26 each; both examples pass in both builds.
Full clean Release rebuild completed after stopping an accidentally overlapping
owned Release build; subsequent configurations were sequential. No unrelated
application was terminated. Strict warnings and all original tests retained.

## Consolidated milestone and publication checkpoint

| Milestone | Implemented | Verified evidence | Formal acceptance | Blockers |
|---|---|---|---|---|
| M9 Concurrency | Yes | Barrier/promise tests, restart/close, supported TSan concurrency run | Pending owner | None in approved scope |
| M10 Maintenance | Yes | Unchanged WAL/full history, corruption/refusal, removal faults/process kills | Pending owner | Canonical full-history WAL cannot safely shrink; only duplicate checkpoint reclaimed |
| M11 CLI | Yes | Real quoted/binary/error/reopen transcripts and hosted builds/tests | Pending owner | No SQL, multiline grammar or implicit repair intended |
| M12 Benchmarks | Yes | Three raw Release trials, checked data/size, variability/methodology | Pending owner | Bounded warm shared-machine workload only |
| M13 Automated quality | Yes | Local policy/docs/history checks; six hosted jobs green on implementation SHA | Pending owner | No hardware power-loss/production certification |

Counts: **13/15 implemented and verified (86.7% implementation progress)**;
**0 formally owner-accepted**. M14 portfolio and M15 release remain unstarted and
require separate authorization after owner review. No prerequisite acceptance
was fabricated. The current mission explicitly authorized the sequential work.

Five milestone commits were pushed without rewriting history:

| Milestone | Commit | Hosted workflow |
|---|---|---|
| M9 | edb463b | [51133100190](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51133100190), four jobs passed |
| M10 | 42e4589 | [51134108120](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51134108120), four jobs passed |
| M11 | b9f6333 | [51135397320](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51135397320), four jobs passed |
| M12 | 0a9f012 | [51136260470](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51136260470), four jobs passed |
| M13 | 7bbce3d | [51139047192](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51139047192), six jobs passed |

Repository [pratiklachwani7-prog/RewindDB](https://github.com/pratiklachwani7-prog/RewindDB)
is PUBLIC, explicitly approved by the user after initial safety inspection.
Ownership, branch and remote SHA were checked. Initial main already matched the
M8 baseline before this execution; it was not overwritten. No force push,
visibility change, branch-protection bypass, deployment or credential disclosure.
The final evidence/documentation commit follows the five milestone commits;
`git log -1` and Actions for main identify that exact final checkpoint SHA/run.

Documentation: current README/ROADMAP/status/handover, requirements/acceptance,
API/concurrency/maintenance/CLI/CI contracts, benchmark evidence and learning index.
Historical reports remain unchanged. 40 Markdown documents, longest 439 lines,
all local file targets resolve; anchors/external URLs not checked. Six new learning
topics bring the total to 23, all Not Started; no continuation split was needed.

M12 medians: native PUT 1102.35 us, native DELETE 1067.56 us; mixed memory
169205 aggregate operations/s versus native-synced mixed 4441.21. Maintenance
reclaimed 82,480 redundant bytes (164,928 -> 82,448 total accounted bytes), no
WAL event removed. See [methodology/raw evidence](../benchmarks/M12_REPORT.md);
these are not production throughput or causal recovery-speed guarantees.

Remaining verification limits: true allocator failure and uint64 exhaustion,
hardware power cuts/Windows namespace durability, cold/large/concurrent scaling
benchmarks, general adversarial-file security audit and independent reviewer.
Sanitizers cover executed tests only. Next owner review concerns documented
retention/maintenance limitations, concurrency lifetime contract and release
claims; M14/M15 are not automatically started.
