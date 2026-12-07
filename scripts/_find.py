#!/usr/bin/env python3
"""Developer helper (Draftling variant): prints the lines of a file that match a pattern, with their numbers.
    python scripts/_find.py <file> <regex> [out-file]"""
import io
import re
import sys

path, pattern = sys.argv[1], sys.argv[2]
out = io.open(sys.argv[3], "w", encoding="utf-8") if len(sys.argv) > 3 else None
for i, line in enumerate(io.open(path, encoding="utf-8", errors="replace").read().splitlines()):
    if re.search(pattern, line):
        text = "%d: %s\n" % (i + 1, line[:220])
        if out:
            out.write(text)
        else:
            sys.stdout.buffer.write(text.encode("utf-8"))
if out:
    out.close()
