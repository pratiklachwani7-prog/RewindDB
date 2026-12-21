"""Check local Markdown targets and the project's document length convention."""

from pathlib import Path
import re
import sys
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parent.parent
LINK = re.compile(r"\[[^\]]*\]\(([^)]+)\)")


def main() -> int:
    errors: list[str] = []
    documents = [
        path for path in ROOT.rglob("*.md")
        if not any(part.startswith("build") or part == ".git"
                   for part in path.relative_to(ROOT).parts)
    ]
    longest = 0
    for path in documents:
        content = path.read_text(encoding="utf-8")
        count = len(content.splitlines())
        longest = max(longest, count)
        if count > 600:
            errors.append(f"{path.relative_to(ROOT)}: {count} lines exceeds 600")
        for raw in LINK.findall(content):
            target = raw.strip().strip("<>").split("#", 1)[0]
            if not target or re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:", target):
                continue
            resolved = (path.parent / unquote(target)).resolve()
            if not resolved.exists():
                errors.append(f"{path.relative_to(ROOT)}: missing link target {raw}")
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    print(f"PASS: {len(documents)} Markdown documents, longest {longest} lines; "
          "all local file links resolve (anchors/external URLs not checked)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
