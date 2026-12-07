#!/usr/bin/env python3
"""Draftling variant: fetches PDF.js (Mozilla, Apache-2.0) for the file manager's PDF preview and stores it
gzip-compressed in web/pdfjs/, where platformio.ini embeds it into the firmware (device/FlashAssets.h).

    python scripts/import_pdfjs.py           # fetch when missing (a no-op once the files are there)
    python scripts/import_pdfjs.py --force   # fetch again

Version 3.11.174: classic scripts (no ES modules), so it runs on older phones and tablets too. The page opens
PDFs with isEvalSupported: false, which closes the font-code hole of this version (CVE-2024-4367).

The SHA-256 of each file is written to web/pdfjs/SHA256SUMS on the first fetch and checked on every later one,
so a changed file on the mirror is noticed instead of being built in.
"""
import gzip
import hashlib
import io
import os
import sys
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "web", "pdfjs")
VERSION = "3.11.174"
MIRRORS = [
    "https://unpkg.com/pdfjs-dist@{v}/{path}",
    "https://cdn.jsdelivr.net/npm/pdfjs-dist@{v}/{path}",
]
FILES = [  # (path in the package, name in web/pdfjs, compressed)
    ("build/pdf.min.js", "pdf.min.js.gz", True),
    ("build/pdf.worker.min.js", "pdf.worker.min.js.gz", True),
    ("LICENSE", "LICENSE", False),
]


def fetch(path):
    last = None
    for mirror in MIRRORS:
        url = mirror.format(v=VERSION, path=path)
        try:
            with urllib.request.urlopen(url, timeout=60) as r:
                data = r.read()
            if len(data) < 1000 and path != "LICENSE":
                raise ValueError("answer too short (%d bytes)" % len(data))
            return data, url
        except Exception as e:  # the next mirror
            last = "%s: %s" % (url, e)
    raise SystemExit("import_pdfjs: could not fetch %s (%s)" % (path, last))


def read_sums(path):
    sums = {}
    if os.path.exists(path):
        with io.open(path, encoding="utf-8") as f:
            for line in f:
                parts = line.split()
                if len(parts) == 2:
                    sums[parts[1]] = parts[0]
    return sums


def main():
    force = "--force" in sys.argv
    os.makedirs(OUT, exist_ok=True)
    targets = [os.path.join(OUT, name) for _, name, _ in FILES]
    if not force and all(os.path.exists(t) and os.path.getsize(t) > 0 for t in targets):
        print("import_pdfjs: web/pdfjs is there (PDF.js %s)" % VERSION)
        return
    sums_path = os.path.join(OUT, "SHA256SUMS")
    known = read_sums(sums_path)
    sums = {}
    for path, name, compress in FILES:
        data, url = fetch(path)
        digest = hashlib.sha256(data).hexdigest()
        if path in known and known[path] != digest:
            raise SystemExit("import_pdfjs: %s differs from the file fetched before (SHA-256 %s, was %s); not used"
                             % (url, digest, known[path]))
        sums[path] = digest
        target = os.path.join(OUT, name)
        if compress:
            # mtime=0: the same input gives the same bytes, so the firmware does not change from build to build.
            packed = gzip.compress(data, compresslevel=9, mtime=0)
            with open(target, "wb") as f:
                f.write(packed)
            print("import_pdfjs: %s %d bytes -> %s %d bytes" % (path, len(data), name, len(packed)))
        else:
            with open(target, "wb") as f:
                f.write(data)
            print("import_pdfjs: %s" % name)
    with io.open(sums_path, "w", encoding="utf-8", newline="\n") as f:
        for path, digest in sums.items():
            f.write("%s %s\n" % (digest, path))


if __name__ == "__main__":
    main()
