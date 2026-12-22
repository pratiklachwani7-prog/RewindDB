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
