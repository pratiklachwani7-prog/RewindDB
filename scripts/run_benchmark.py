"""Record three sequential runs; no timing assertions or external dependencies."""
import csv
from pathlib import Path
import subprocess
import sys

executable, destination = sys.argv[1:]
path = Path(destination)
path.parent.mkdir(parents=True, exist_ok=True)
with path.open("x", newline="", encoding="utf-8") as output:
    writer = csv.writer(output)
    writer.writerow(["trial", "metric", "value", "unit"])
    for trial in range(1, 4):
        result = subprocess.run([executable], check=True, text=True, capture_output=True, timeout=60)
        for row in csv.reader(result.stdout.splitlines()[1:]):
            writer.writerow([trial, *row])
        print(f"Recorded trial {trial}: {path}")
