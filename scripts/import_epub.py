#!/usr/bin/env python3
"""Draftling variant: brings Draftling's EPUB reader (MIT, Copyright (c) 2025 clackups) into lib/draftling_epub/.

The files are copied from the Draftling tree next to this project, unchanged except for one line: this
framework (Arduino-ESP32 2.0, ESP-IDF 4.4) has the ROM's miniz header at esp32s3/rom/miniz.h, not miniz.h.
Running it again copies again (the result is the same).

    python scripts/import_epub.py [path to draftling-main]
"""
import io
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "..", "() addons to include", "draftling-main")
EDITOR = os.path.join(SRC, "firmware", "components", "editor")
DEST = os.path.join(ROOT, "lib", "draftling_epub")

MINIZ = '''#if __has_include("esp32s3/rom/miniz.h")
#include "esp32s3/rom/miniz.h"   /* Arduino-ESP32 2.0 / ESP-IDF 4.4 (Draftling Phone OS variant) */
#else
#include "miniz.h"
#endif'''


def main():
    os.makedirs(DEST, exist_ok=True)
    shutil.copyfile(os.path.join(EDITOR, "private_include", "epub.h"), os.path.join(DEST, "epub.h"))
    shutil.copyfile(os.path.join(SRC, "LICENSE"), os.path.join(DEST, "LICENSE"))
    with io.open(os.path.join(EDITOR, "epub.cpp"), encoding="utf-8", newline="") as f:
        text = f.read()
    if '#include "miniz.h"' not in text:
        sys.exit("import_epub: epub.cpp has no '#include \"miniz.h\"' line; check the Draftling version")
    text = text.replace('#include "miniz.h"', MINIZ, 1)
    with io.open(os.path.join(DEST, "epub.cpp"), "w", encoding="utf-8", newline="") as f:
        f.write(text)
    with io.open(os.path.join(DEST, "library.json"), "w", encoding="utf-8") as f:
        f.write('{\n  "name": "draftling_epub",\n  "version": "1.0.0",\n'
                '  "description": "EPUB reading from Draftling (MIT, clackups)",\n'
                '  "license": "MIT",\n  "frameworks": "arduino",\n  "platforms": "espressif32"\n}\n')
    print("import_epub: copied epub.h, epub.cpp and LICENSE to lib/draftling_epub")


if __name__ == "__main__":
    main()
