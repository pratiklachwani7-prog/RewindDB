"""Kill only owned child processes using isolated temporary database fixtures."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import time

worker = str(Path(sys.argv[1]).resolve())
flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0


def run(mode, path, marker):
    subprocess.run([worker, mode, str(path), str(marker)], check=True, timeout=10,
                   creationflags=flags)


with tempfile.TemporaryDirectory(prefix="rewinddb-crash-") as folder:
    root = Path(folder).resolve()
    for mode in ["before", "partial", "synced", "after", "hold",
                 "snapshot_before", "snapshot_after", "snapshot_partial", "compact_before", "compact_after"]:
        path, marker = root / (mode + ".wal"), root / (mode + ".ready")
        run("init", path, marker)
        child = subprocess.Popen([worker, mode, str(path), str(marker)], creationflags=flags)
        try:
            deadline = time.monotonic() + 10
            while not marker.exists():
                if child.poll() is not None:
                    raise RuntimeError(f"{mode}: child exited before checkpoint")
                if time.monotonic() >= deadline:
                    raise TimeoutError(f"{mode}: checkpoint timeout")
                time.sleep(0.01)
            if mode == "hold":
                run("locked", path, marker)
        finally:
            if child.poll() is None:
                child.kill()
            child.wait(timeout=10)
        expected = "check5" if mode in ["synced", "after"] or mode.startswith(("snapshot_", "compact_")) else "check4"
        if mode == "partial":
            run("repair", path, root / "partial.evidence")
        run(expected, path, marker)
        run(expected, path, marker)
        print(f"PASS process kill: {mode}")
