"""Report variability from real per-trial averages, never invented percentiles."""
from collections import defaultdict
import csv
from pathlib import Path
import statistics
import sys

values = defaultdict(list)
units = {}
with Path(sys.argv[1]).open(encoding="utf-8") as source:
    for row in csv.DictReader(source):
        values[row["metric"]].append(float(row["value"]))
        units[row["metric"]] = row["unit"]
for name, samples in values.items():
    if len(samples) != 3 or min(samples) < 0:
        raise RuntimeError(f"invalid sample set: {name}")
for name in ["checksum", "wal_size", "snapshot_size", "compact_before", "compact_after"]:
    if len(set(values[name])) != 1:
        raise RuntimeError(f"workload/result changed across trials: {name}")
print("| Metric | Minimum | Median | Maximum | Unit |")
print("|---|---:|---:|---:|---|")
for name, samples in values.items():
    print(f"| {name} | {min(samples):.6g} | {statistics.median(samples):.6g} | {max(samples):.6g} | {units[name]} |")
