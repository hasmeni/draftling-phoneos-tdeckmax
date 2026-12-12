#!/usr/bin/env python3
"""One-off (2026-12-12): the last places where the product was still called after Draftling.

  * DRAFTLING_VARIANT.md becomes DEVELOPMENT_NOTES.md, and every link to it follows.
  * The code comments "Draftling variant" become "Inkdeck".

Left as they are on purpose: lib/draftling_epub (Draftling's own EPUB code, named after its author's project), the
credits and "inspired by Draftling" lines, and Draftling as the name of the original project ("Draftling's layout",
"Draftling's Markdown parser"). Running it again changes nothing. Writes a summary to scripts/_rename_result.txt.
"""
import io
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIP_DIRS = {".git", ".pio", "backup", "release", "node_modules", "__pycache__"}
SKIP_PATHS = {os.path.join("lib", "draftling_epub"), os.path.join("web", "pdfjs")}
EXTENSIONS = {".h", ".hpp", ".c", ".cpp", ".py", ".ps1", ".md", ".toml", ".ini", ".json", ".yml", ".yaml", ".html",
              ".mjs", ".js", ".csv"}
THIS = os.path.abspath(__file__)

# Longest first, so that "the Draftling variant" is not turned into "the Inkdeck" by the shorter rule.
REPLACEMENTS = [
    ("DRAFTLING_VARIANT.md", "DEVELOPMENT_NOTES.md"),
    ("The Draftling variant", "Inkdeck"),
    ("the Draftling variant", "Inkdeck"),
    ("(Draftling variant)", "(Inkdeck)"),
    ("Draftling variant", "Inkdeck"),
]


def files():
    for dirpath, dirnames, filenames in os.walk(ROOT):
        rel = os.path.relpath(dirpath, ROOT)
        dirnames[:] = [d for d in dirnames
                       if d not in SKIP_DIRS and os.path.normpath(os.path.join(rel, d)) not in SKIP_PATHS]
        for name in filenames:
            path = os.path.join(dirpath, name)
            if os.path.abspath(path) == THIS:
                continue
            if os.path.splitext(name)[1].lower() in EXTENSIONS:
                yield path


def main():
    report = []
    old = os.path.join(ROOT, "DRAFTLING_VARIANT.md")
    new = os.path.join(ROOT, "DEVELOPMENT_NOTES.md")
    if os.path.exists(old) and not os.path.exists(new):
        os.rename(old, new)
        report.append("renamed DRAFTLING_VARIANT.md -> DEVELOPMENT_NOTES.md")
    total = 0
    for path in files():
        try:
            with io.open(path, encoding="utf-8", newline="") as f:
                text = f.read()
        except (UnicodeDecodeError, OSError):
            continue
        changed = text
        for a, b in REPLACEMENTS:
            changed = changed.replace(a, b)
        if changed != text:
            with io.open(path, "w", encoding="utf-8", newline="") as f:
                f.write(changed)
            count = sum(text.count(a) for a, _ in REPLACEMENTS)
            total += count
            report.append("%4d  %s" % (count, os.path.relpath(path, ROOT)))
    left = []
    for path in files():
        try:
            with io.open(path, encoding="utf-8", newline="") as f:
                for n, line in enumerate(f, 1):
                    if "Draftling variant" in line or "DRAFTLING_VARIANT" in line:
                        left.append("%s:%d" % (os.path.relpath(path, ROOT), n))
        except (UnicodeDecodeError, OSError):
            continue
    report.append("total replacements: %d" % total)
    report.append("left over: %d %s" % (len(left), " ".join(left[:20])))
    with io.open(os.path.join(ROOT, "scripts", "_rename_result.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(report) + "\n")
    print("\n".join(report))


if __name__ == "__main__":
    main()
