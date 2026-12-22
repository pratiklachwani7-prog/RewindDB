"""Small explicit policy check for this repository's controlled workflow."""
from pathlib import Path
import re

root = Path(__file__).resolve().parent.parent
text = (root / ".github/workflows/ci.yml").read_text(encoding="utf-8")
forbidden = ["pull_request_target", "permissions: write-all", "continue-on-error:",
             "${{ secrets.", "${{ github.event."]
for token in forbidden:
    if token in text:
        raise SystemExit(f"Workflow policy refused token: {token}")
if not re.search(r"permissions:\s*\n\s+contents: read", text):
    raise SystemExit("Workflow needs read-only contents permission")
uses = re.findall(r"uses:\s*(\S+)", text)
if not uses or any(not re.fullmatch(r"actions/checkout@[0-9a-f]{40}", action) for action in uses):
    raise SystemExit("Every external action must be the pinned checkout reviewed here")
required = ["persist-credentials: false", "fetch-depth: 0", "windows-latest", "ubuntu-latest",
            "Debug", "Release", "--parallel 1", "ctest --test-dir build", "--output-on-failure",
            "scripts/check_docs.py", "scripts/scan_secrets.py --history", "scripts/check_workflow.py",
            "REWINDDB_SANITIZER=address", "REWINDDB_SANITIZER=thread", "scripts/probe_tsan.py",
            "scripts/check_install.py build --config"]
for token in required:
    if token not in text:
        raise SystemExit(f"Workflow policy missing: {token}")
print("PASS workflow policy: pinned actions, read-only permission, platform/test/security/sanitizer gates")
