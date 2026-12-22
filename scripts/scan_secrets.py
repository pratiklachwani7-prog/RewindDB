"""Bounded pattern scan of tracked files or every unique historical Git blob.

Only object/path identifiers are printed, never matched secret material.
This is a basic repository hygiene check, not a complete credential audit.
"""
import re
import subprocess
import sys

patterns = [
    rb"(?:github_pat_|ghp_)[A-Za-z0-9_]{20,}",
    rb"-----BEGIN (?:[A-Z]+ )?PRIVATE KEY-----",
    rb"AKIA[A-Z0-9]{16}",
    rb"(?i)(?:password|api_key|access_token)\s*[:=]\s*['\"][A-Za-z0-9_+/=-]{16,}['\"]",
]
history = "--history" in sys.argv
if history:
    lines = subprocess.check_output(["git", "rev-list", "--objects", "--all"]).splitlines()
    candidates = {line.split(b" ", 1)[0]: line.split(b" ", 1)[-1] for line in lines}
else:
    lines = subprocess.check_output(["git", "ls-files", "-s", "-z"]).split(b"\0")
    candidates = {}
    for line in filter(None, lines):
        metadata, path = line.split(b"\t", 1)
        candidates[metadata.split()[1]] = path

findings = []
count = 0
child = subprocess.Popen(["git", "cat-file", "--batch"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
try:
    for oid, path in candidates.items():
        child.stdin.write(oid + b"\n")
        child.stdin.flush()
        header = child.stdout.readline().split()
        size = int(header[2])
        content = child.stdout.read(size)
        child.stdout.read(1)
        if header[1] != b"blob":
            continue
        count += 1
        if any(re.search(pattern, content) for pattern in patterns):
            findings.append((oid.decode(), path.decode(errors="replace")))
finally:
    child.stdin.close()
    child.wait(timeout=10)
for oid, path in findings:
    print(f"Potential secret marker: object {oid}, path {path}")
print(f"Scanned {count} unique {'historical' if history else 'tracked'} blobs; {len(findings)} findings")
raise SystemExit(bool(findings))
