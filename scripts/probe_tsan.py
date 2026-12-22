"""Check the installed TSan runtime using a separate, known race-free program.

Only recognized startup memory-layout failures defer the optional TSan job.
Compile errors, unknown failures, and actual test failures are never suppressed.
No ASLR/sysctl/security settings are changed.
"""
from pathlib import Path
import os
import subprocess
import tempfile

source = "#include <thread>\nint main(){int x=0;std::thread([&]{x=1;}).join();return x!=1;}\n"
supported = True
with tempfile.TemporaryDirectory(prefix="rewinddb-tsan-probe-") as folder:
    root = Path(folder)
    path = root / "probe.cpp"
    path.write_text(source, encoding="utf-8")
    executable = root / "probe"
    subprocess.run(["g++", "-std=c++20", "-g", "-O1", "-fsanitize=thread", "-pthread",
                    str(path), "-o", str(executable)], check=True, timeout=60)
    for _ in range(3):
        result = subprocess.run([str(executable)], capture_output=True, text=True, timeout=15)
        if result.returncode:
            if "FATAL: ThreadSanitizer: unexpected memory mapping" in result.stderr:
                print("::notice::TSan runtime unavailable: startup memory layout incompatibility; concurrency sanitizer qualification deferred")
                supported = False
                break
            print(result.stdout, result.stderr)
            raise SystemExit(result.returncode or 1)
value = "true" if supported else "false"
print(f"supported={value}")
if "GITHUB_OUTPUT" in os.environ:
    with Path(os.environ["GITHUB_OUTPUT"]).open("a", encoding="utf-8") as output:
        output.write(f"supported={value}\n")
