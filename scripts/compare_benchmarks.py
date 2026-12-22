"""Summarize recorded medians, preserving raw trials as the source of truth."""
import csv
from collections import defaultdict
from pathlib import Path
import statistics
import sys


def read(path):
    values = defaultdict(list)
    units = {}
    with Path(path).open(encoding="utf-8") as source:
        for row in csv.DictReader(source):
            values[row["metric"]].append(float(row["value"]))
            units[row["metric"]] = row["unit"]
    return {key: statistics.median(value) for key, value in values.items()}, units


before, units = read(sys.argv[1])
after, _ = read(sys.argv[2])
for key in ["checksum", "wal_size", "snapshot_size", "pointer_width"]:
    if before[key] != after[key]:
        raise RuntimeError(f"comparison mismatch: {key}")
print("| Metric | Baseline median | Candidate median | Unit | Change |")
print("|---|---:|---:|---|---:|")
for key in before:
    change = (after[key] / before[key] - 1) * 100
    print(f"| {key} | {before[key]:.6g} | {after[key]:.6g} | {units[key]} | {change:+.1f}% |")
