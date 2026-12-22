"""Update the canonical continuation checkpoint after a verified milestone.

Historical reports stay intact; callers supply observed verification/publication.
"""
from pathlib import Path
import re
import sys

milestone = int(sys.argv[1])
tests = int(sys.argv[2])
publication = sys.argv[3]
root = Path(__file__).resolve().parent.parent

summary = (f"M1-M{milestone} implemented and locally verified; formal owner acceptance pending. "
           f"Debug/Release {tests}/{tests} registrations each. {publication}")
block = ("<!-- CURRENT_CHECKPOINT -->\n"
         f"## Current continuation checkpoint\n\n{summary}\n\n"
         "Current authority: sequential M9-M13, including verified normal pushes. "
         "Public publication explicitly approved; no force push or visibility change.\n\n"
         "Evidence: [M9-M13 report](docs/verification/M9_M13_DELIVERY.md). "
         f"Next: {'M' + str(milestone + 1) if milestone < 13 else 'owner review, then separately authorized M14/M15'}.\n"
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
        for label, value in [("Implementation", f"M1-M{milestone} locally verified; formal acceptance pending"),
                             ("Verification", f"Debug {tests}/{tests}; Release {tests}/{tests}; examples passed"),
                             ("Publication", publication),
                             ("Planning", "Explicit sequential M9-M13 authorization; PUBLIC publication approved")]:
            text = re.sub(r"\| " + label + r" \|[^\n]*", f"| {label} | {value} |", text)
    if name == "HANDOVER.md" and "## Historical M1-M8 checkpoint details" not in text:
        text = text.replace("Read [status]", "## Historical M1-M8 checkpoint details\n\nRead [status]", 1)
    path.write_text(text, encoding="utf-8", newline="\n")
path = root / "ROADMAP.md"
text = path.read_text(encoding="utf-8")
for value in range(9, milestone + 1):
    lines = text.splitlines()
    text = "\n".join(re.sub(r"\| Planned \|$", "| Verified locally; owner acceptance pending |", line)
                     if line.startswith(f"| M{value} ") else line for line in lines) + "\n"
path.write_text(text, encoding="utf-8", newline="\n")
print(summary)
