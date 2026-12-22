# M12 bounded performance report

Windows 11 Pro 10.0.26300; Intel Core i7-10750H @ 2.60GHz; GCC 15.2.0 MinGW
i686 UCRT, C++20, Release `-O3 -DNDEBUG`, 32-bit process. About 2.78 GiB free RAM
checked before runs. Standard-library/native OS code only, no containers.

## Methodology

[Raw three-trial CSV](M12_CURRENT.csv); [harness](../../benchmarks/bounded.cpp).
Same fixed key order per trial; fresh owned temporary files/process per trial.
128 keys, 64-byte keys/values, four versions each (512 PUTs). Reads: 100,000 GET,
GET AT boundary 256 and copied HISTORY calls. No cold-cache setup or OS cache
flushing. Prior fill warms data. Five reopen samples averaged per trial, in fixed
WAL-only -> checkpoint -> post-maintenance order. Reported latency is mean time
per operation within each trial, then min/median/max of three trials; not p95.

Native durable writes synchronize each mutation through FlushFileBuffers; memory
operations do not. DELETE uses separate 32-key, one-version fixtures, setup outside
timing. Mixed workload: 2 writers x32 unique PUTs plus 2 readers x128 anchor GETs,
starting from one anchor. Barrier starts work; throughput includes thread creation
and joins. Aggregate operations/s includes both reads and writes, not writes/s.
No durability-off mode or incomparable before/after optimization claim.

Maintenance measures full-history validation/removal of the duplicate checkpoint,
not event pruning. Peak working set includes runtime/threads/fixtures and is not
database-only heap. Every workload checks revisions/history/results. Old M8 raw
baseline/candidate files are preserved; M9 locking changes preclude treating
current runs as an equivalent M8 optimization comparison.

| Metric | Minimum | Median | Maximum | Unit |
|---|---:|---:|---:|---|
| Memory PUT | 0.648633 | 0.649805 | 0.655078 | us/op |
| GET | 0.225273 | 0.236249 | 0.253518 | us/op |
| GET AT | 0.240397 | 0.240424 | 0.244456 | us/op |
| HISTORY | 0.498099 | 0.49996 | 0.514298 | us/op |
| Native WAL PUT | 1089.79 | 1102.35 | 1110.99 | us/op |
| Memory DELETE | 0.259375 | 0.26875 | 0.275 | us/op |
| Native WAL DELETE | 960.659 | 1067.56 | 1137.17 | us/op |
| Memory mixed | 165068 | 169205 | 202007 | aggregate ops/s |
| Native WAL mixed | 4282.58 | 4441.21 | 4518.93 | aggregate ops/s |
| WAL-only reopen | 2685.58 | 3008.42 | 3103.12 | us/open |
| Snapshot | 11843 | 12327.8 | 14834.6 | us |
| Snapshot + WAL reopen | 2940.8 | 2982.94 | 3215.68 | us/open |
| Maintenance | 2750.7 | 2763.2 | 3746.3 | us |
| Reopen after maintenance | 1375.8 | 1467.28 | 1538.48 | us/open |

Sizes identical across all trials: WAL 82,448 bytes; snapshot 82,480; maintenance
164,928 -> 82,448 bytes. All 512 mutation events remain; 161.031 WAL bytes/event
includes header/framing. Median process peak working set approximately 7.41 MB.

## Interpretation and limits

Native sync/full-candidate copying remain expensive relative to memory operations;
this report does not separate their individual contributions. Serialized writes
preserve correctness; no claim of linear scaling with more threads. No M12 engine
optimization was justified or performed solely to improve benchmark numbers.

WAL-only and post-maintenance opens use the same unchanged WAL, yet timings differ.
This exposes phase/cache/allocator effects: do not attribute the entire difference
to maintenance. Only removal of redundant checkpoint bytes is demonstrated directly.
Small three-run warm datasets and shared-machine load limit generalization; no
production throughput, cold-start, large-history, energy or power-loss claim.

Reproduce after enabling the optional Release target:

```powershell
rtk proxy cmake --build build-release --parallel 1
rtk proxy python scripts/run_benchmark.py .\build-release\rewinddb_benchmark.exe fresh-results.csv
rtk proxy python scripts/summarize_benchmark.py fresh-results.csv
```
