#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Collect original license/notice texts for bundled source dependencies."""
from pathlib import Path
import shutil
import sys
repo, vendor, sqlite_port, out = map(Path, sys.argv[1:])
def collect(root, dest):
    for p in root.rglob("*"):
        if not p.is_file():
            continue
        name=p.name.lower()
        if not (name.startswith(("license","licence","copying","copyright","notice","third_party","third-party","unlicense")) or name == "authors"):
            continue
        to=dest / p.relative_to(root)
        to.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(p,to)
for name in ("openmw","mudcrab","nifly","recast","sdl"):
    collect(repo/"sources"/name,out/"imported"/name)
collect(vendor,out/"cargo")
collect(sqlite_port,out/"sqlite")
