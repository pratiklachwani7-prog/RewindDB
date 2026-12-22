"""Update the canonical continuation checkpoint after a verified milestone.

Historical reports stay intact; callers supply observed verification/publication.
"""
from pathlib import Path
import re
import sys
from datetime import datetime, timedelta, timezone

milestone = int(sys.argv[1])
tests = int(sys.argv[2])
publication = sys.argv[3]
pending_hosted = "--pending-hosted" in sys.argv[4:]
verified = milestone - 1 if pending_hosted else milestone
root = Path(__file__).resolve().parent.parent

summary = (f"M1-M{verified} implemented and locally verified; "
           + (f"M{milestone} implemented/local checks passed, hosted verification pending; " if pending_hosted else "")
           + "formal owner acceptance pending. "
           f"Debug/Release {tests}/{tests} registrations each. {publication}")
block = ("<!-- CURRENT_CHECKPOINT -->\n"
         f"## Current continuation checkpoint\n\n{summary}\n\n"
         "Current authority: sequential M9-M13, including verified normal pushes. "
         "Public publication explicitly approved; no force push or visibility change.\n\n"
         "Evidence: [M9-M13 report](docs/verification/M9_M13_DELIVERY.md). "
         f"Next: {'finish M13 exact-SHA hosted checks' if pending_hosted else 'M' + str(milestone + 1) if milestone < 13 else 'owner review, then separately authorized M14/M15'}.\n"
         "<!-- /CURRENT_CHECKPOINT -->\n")
for name in ["README.md", "PROJECT_STATUS.md", "HANDOVER.md"]:
    path = root / name
    text = path.read_text(encoding="utf-8")
    if "<!-- CURRENT_CHECKPOINT -->" in text:
        text = re.sub(r"<!-- CURRENT_CHECKPOINT -->.*?<!-- /CURRENT_CHECKPOINT -->\n?",
                      lambda _: block, text, flags=re.S)
    else:
        first, rest = text.split("\n", 1)
        text = first + "\n\n" + block + "\n" + rest.lstrip("\n")
    if name == "README.md":
        text = re.sub(r"\*\*Current checkpoint:\*\*.*?(?=## Build locally)",
                      f"**Current checkpoint:** {summary}\n\n", text, flags=re.S)
        if milestone >= 9:
            text = text.replace("Calls on one\ndatabase require one thread or external serialization.",
                                "Shared reader/exclusive writer locks synchronize calls; join users before destruction.")
            text = text.replace("Ownership is exclusive and thread confined.", "Process ownership is exclusive; instance calls are synchronized.")
    if name == "PROJECT_STATUS.md":
        text = re.sub(r"As of \d{4}-\d{2}-\d{2}", "As of " +
                      datetime.now(timezone(timedelta(hours=5, minutes=30))).date().isoformat(), text)
        for label, value in [("Implementation", f"M1-M{verified} verified; " + ("M13 hosted checks pending" if pending_hosted else "formal acceptance pending")),
                             ("Verification", f"Debug {tests}/{tests}; Release {tests}/{tests}; examples passed"),
                             ("Publication", publication),
                             ("Planning", "Explicit sequential M9-M13 authorization; PUBLIC publication approved")]:
            text = re.sub(r"\| " + label + r" \|[^\n]*", f"| {label} | {value} |", text)
    if name == "HANDOVER.md" and "## Historical M1-M8 checkpoint details" not in text:
        text = text.replace("Read [status]", "## Historical M1-M8 checkpoint details\n\nRead [status]", 1)
    path.write_text(text, encoding="utf-8", newline="\n")
path = root / "ROADMAP.md"
text = path.read_text(encoding="utf-8")
for value in range(9, verified + 1):
    lines = text.splitlines()
    text = "\n".join(re.sub(r"\|[^|]*\|$", "| Verified locally; owner acceptance pending |", line)
                     if line.startswith(f"| M{value} ") else line for line in lines) + "\n"
path.write_text(text, encoding="utf-8", newline="\n")
if pending_hosted:
    text = "\n".join(re.sub(r"\|[^|]*\|$", "| Implemented; local checks passed; hosted verification pending |", line)
                     if line.startswith(f"| M{milestone} ") else line for line in text.splitlines()) + "\n"
    path.write_text(text, encoding="utf-8", newline="\n")
print(summary)
