#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Inventory all tracked source files and exact duplicate blobs, without modifying them."""
import collections
import itertools
import json
from pathlib import Path
import subprocess
ROOT = Path(__file__).resolve().parents[1]
def main():
    report = json.loads((ROOT / "docs/source-import-result.json").read_text())
    blobs = collections.defaultdict(list)
    projects = []
    for source in report:
        prefix = source["directory"]
        raw = subprocess.check_output(["git","ls-tree","-r","-z","HEAD:"+prefix],cwd=ROOT)
        counts = collections.Counter()
        count = 0
        for line in raw.split(b"\0"):
            if not line: continue
            meta, name = line.split(b"\t",1)
            mode, kind, oid = meta.decode().split()
            if kind != "blob": raise RuntimeError("Unexpected nested gitlink")
            path = name.decode("utf-8")
            blobs[oid].append((prefix,path))
            counts[Path(path).suffix.lower() or "(none)"] += 1
            count += 1
        projects.append({"directory":prefix,"files":count,"extensions":dict(counts)})
    pairs = collections.Counter()
    for paths in blobs.values():
        for pair in itertools.combinations(sorted({p[0] for p in paths}),2):
            pairs[" | ".join(pair)] += 1
    total = sum(p["files"] for p in projects)
    print(json.dumps({"files":total,"unique_blobs":len(blobs),
        "repeated_blob_occurrences":total-len(blobs),"cross_project_blobs":sum(len({p[0] for p in v})>1 for v in blobs.values()),
        "cross_project_pairs":dict(pairs),"projects":projects},indent=2))
if __name__=="__main__": main()
