"""Replay documented sessions and verify README code is the compiled example."""
from pathlib import Path
import argparse
import re
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("cli", type=Path)
parser.add_argument("--record", action="store_true", help="Refresh actual CLI output intentionally")
args = parser.parse_args()
root = Path(__file__).resolve().parent.parent
readme = (root / "README.md").read_text(encoding="utf-8")
blocks = re.findall(r"```cpp\n(.*?)```", readme, re.S)
source = (root / "examples/history.cpp").read_text(encoding="utf-8")
if len(blocks) != 1 or blocks[0].strip() != source.strip():
    raise SystemExit("README C++ must match the compiled examples/history.cpp exactly")

cli = str(args.cli.resolve())
demo = root / "docs/portfolio"
with tempfile.TemporaryDirectory(prefix="rewinddb-portfolio-") as folder:
    commands = (demo / "CLI_INPUT.txt").read_text(encoding="utf-8")
    result = subprocess.run([cli], input=commands, text=True, capture_output=True,
                            cwd=folder, timeout=20)
    if result.returncode or result.stderr:
        raise SystemExit(f"Documented session failed: {result.stdout}\n{result.stderr}")
    if args.record:
        (demo / "CLI_OUTPUT.txt").write_text(result.stdout, encoding="utf-8", newline="\n")
    if result.stdout != (demo / "CLI_OUTPUT.txt").read_text(encoding="utf-8"):
        raise SystemExit("Recorded CLI output differs from real engine output")
    if not (Path(folder) / "portfolio.wal").is_file():
        raise SystemExit("Session did not create the expected WAL")
    if (Path(folder) / "portfolio.wal.snapshot").exists():
        raise SystemExit("Session did not remove the redundant snapshot")

    grammar = (root / "docs/architecture/CLI.md").read_text(encoding="utf-8")
    for transcript in re.findall(r"```text\n(.*?)```", grammar, re.S):
        result = subprocess.run([cli], input=transcript, text=True, capture_output=True,
                                cwd=folder, timeout=20)
        if result.returncode or result.stderr:
            raise SystemExit(f"CLI reference example failed: {result.stdout}\n{result.stderr}")
print("PASS portfolio: compiled-source agreement, recorded real CLI replay and CLI reference")
