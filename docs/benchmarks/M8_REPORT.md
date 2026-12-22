# M8 bounded indexing measurements

2026-12-22. Local Windows, GCC 15.2 MinGW i686, C++20 Release (-O3/NDEBUG),
32-bit executable. About 2.13 GiB free RAM checked before benchmarking. No
dependencies downloaded or unrelated applications terminated.

## Reproduce

```powershell
rtk proxy cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DREWINDDB_BUILD_BENCHMARKS=ON
rtk proxy cmake --build build-release --parallel 1
rtk proxy python scripts/run_benchmark.py .\build-release\rewinddb_benchmark.exe new-trials.csv
rtk proxy python scripts/compare_benchmarks.py docs/benchmarks/M8_BASELINE.csv docs/benchmarks/M8_CANDIDATE.csv
```

Recorder refuses to overwrite existing output. Benchmark owns an exclusively
created temporary directory and cleans only that fixture. Target is optional/off
by default. Measurements are not correctness timing thresholds.

Workload: 128 keys of 64 bytes, four PUT versions each, 64-byte values; 512 mutations.
Read loops: 100,000 each for GET, GET AT global revision 256, and copied HISTORY.
Persistent PUTs sync individually; five warm reopen samples averaged per trial.
Three sequential fresh-process trials per version. Peak working set is measured
after all operations, not engine-only heap. File sizes/result checksums match.

Baseline: M7 implementation plus the same harness, before changing lookups.
Candidate: transparent string_view hashing/equality removes owned lookup keys.
Raw data: [baseline](M8_BASELINE.csv), [candidate](M8_CANDIDATE.csv).

| Metric | Baseline median | Candidate median | Unit | Change |
|---|---:|---:|---|---:|
| In-memory PUT | 0.669531 | 0.693359 | us/op | +3.6% |
| GET | 0.182878 | 0.137046 | us/op | -25.1% |
| GET AT | 0.190422 | 0.142037 | us/op | -25.4% |
| HISTORY | 0.436274 | 0.391052 | us/op | -10.4% |
| Durable WAL PUT | 1047.28 | 1110 | us/op | +6.0% |
| WAL-only reopen | 2687.88 | 2680 | us/open | -0.3% |
| Snapshot creation | 12781 | 12446 | us/snapshot | -2.6% |
| Snapshot + WAL reopen | 2820.24 | 2753.32 | us/open | -2.4% |
| WAL bytes | 82448 | 82448 | bytes | unchanged |
| Snapshot bytes | 82480 | 82480 | bytes | unchanged |
| Process peak working set | 7163904 | 7139328 | bytes | -0.3% |

## Decision and limitations

Retain transparent lookup: fewer lookup allocations and lower read medians here,
with no format/semantics changes. Keep hash index + sorted vectors/binary search;
no evidence justifies B+ trees, LSM or a latest-value cache. Per-record sync and
full-candidate copying remain persistent-write costs; this experiment does not
isolate their individual contributions. Do not claim durable-write improvement.

Snapshot reopen is slightly slower than WAL-only reopen in both versions because
full WAL is retained/validated and snapshot overlap checked. M7 delivers validated
recovery checkpoints, not measured startup acceleration. Safe WAL segmentation/
retirement needs a separate maintenance design.

Three ordered trials on a shared machine are exploratory, not statistical or
production capacity certification. Background load, warm caches, filesystem and
32-bit address space limit generalization. No cold-start, power-loss, throughput,
large-dataset or concurrent-access claim. All raw values remain available.
