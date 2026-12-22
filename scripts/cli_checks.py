"""Exercise real CLI transcripts against isolated database paths."""
from pathlib import Path
import subprocess
import sys
import tempfile

executable = str(Path(sys.argv[1]).resolve())


def run(lines, expected=0, arguments=()):
    result = subprocess.run([executable, *arguments], input=lines, text=True,
                            capture_output=True, timeout=15)
    if result.returncode != expected:
        raise RuntimeError(f"CLI exit {result.returncode}, expected {expected}: {result.stdout}")
    return result.stdout


with tempfile.TemporaryDirectory(prefix="rewinddb-cli-") as folder:
    path = Path(folder) / "quoted directory.wal"
    output = run(f'''OPEN "{path}"
INFO
PUT "a key" "one value"
GET "a key"
PUT hex:610062 hex:0076
GET hex:610062
DELETE "a key"
GET "a key" AT 1
GET "a key" AT 3
EXISTS "a key"
PUT "a key" ""
HISTORY "a key"
SNAPSHOT
COMPACT
CLOSE
OPEN "{path}"
INFO
GET "a key"
EXIT
''')
    for expected in ["REV 0", "VALUE hex:6f6e652076616c7565 REV 1", "VALUE hex:0076 REV 2",
                     "NOT_FOUND", "FALSE", "HISTORY 3", "DELETE 3", "PUT 4 hex:",
                     "SNAPSHOT OK", "STORAGE", "CLOSED", "REV 4", "VALUE hex: REV 4"]:
        assert expected in output, (expected, output)
    invalid = ["PUT", "GET key AT", "INFO extra", "UNKNOWN", "GET key AT -1",
               "GET key AT 18446744073709551616", "GET key AT 5", "PUT key hex:0",
               "PUT key hex:zz", 'PUT "" x', 'PUT key "unfinished', 'PUT a"b value',
               "EXIT extra"]
    for command in invalid:
        result = run(f'OPEN "{path}"\n{command}\nINFO\nEXIT\n', expected=1)
        assert any(line.startswith("ERROR ") for line in result.splitlines()), result
        assert "REV ERROR" not in result and "REV 4" in result, result
    result = run(f'GET missing\nOPEN "{path}"\nOPEN "{path}"\nINFO\nEXIT\n', expected=1)
    assert "No open database" in result and "CLOSE the current" in result and "REV 4" in result
    plain = Path(folder) / "unrelated.txt"
    plain.write_bytes(b"preserve this unrelated file")
    run(f'OPEN "{plain}"\nEXIT\n', expected=1)
    assert plain.read_bytes() == b"preserve this unrelated file"
    oversized = "x" * (2 * 1048576 + 2 * 1024 + 513)
    result = run(oversized + "\nHELP\nEXIT\n", expected=1)
    assert "bounded command capacity" in result and "OPEN path" in result
    assert "rewinddb> " in run("HELP\nEXIT\n", arguments=("--interactive",))
    assert "OPEN path" in run("", arguments=("--help",))
    run("", expected=2, arguments=("--bad",))
    escaped = Path(folder) / "escape.wal"
    result = run(f'OPEN "{escaped}"\nPUT quote "say \\"hi\\""\nGET quote\n')
    assert "VALUE hex:7361792022686922 REV 1" in result, result
print("PASS CLI transcript")
