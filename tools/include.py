#!/usr/bin/env python3
"""Copy src/ to out/, replacing <!-- include file.html --> with that file's contents.

Usage:   python3 tools/include.py [src] [out]
Lookup:  relative to the including file first, then src/_parts/. Includes nest.
Skips:   folders whose name starts with "_" (keep partials in src/_parts/).
Only .html files are processed; everything else is copied unchanged.
"""
import re, shutil, sys
from pathlib import Path

SRC = Path(sys.argv[1] if len(sys.argv) > 1 else "src").resolve()
OUT = Path(sys.argv[2] if len(sys.argv) > 2 else "out").resolve()
TAG = re.compile(r"<!--\s*include\s+(\S+?)\s*-->")

def render(path, stack=()):
    if path in stack:
        sys.exit("include loop: " + " -> ".join(str(p) for p in (*stack, path)))
    def replace(match):
        for base in (path.parent, SRC / "_parts"):
            target = (base / match.group(1)).resolve()
            if target.is_file():
                return render(target, (*stack, path)).rstrip("\n")
        sys.exit(f"{path}: cannot find include {match.group(1)}")
    return TAG.sub(replace, path.read_text(encoding="utf-8"))

for file in sorted(SRC.rglob("*")):
    rel = file.relative_to(SRC)
    if file.is_dir() or any(part.startswith("_") for part in rel.parts[:-1]):
        continue
    dest = OUT / rel
    dest.parent.mkdir(parents=True, exist_ok=True)
    if file.suffix == ".html":
        dest.write_text(render(file), encoding="utf-8")
    else:
        shutil.copy2(file, dest)
    print(dest.relative_to(OUT.parent) if OUT.parent in dest.parents else dest)
