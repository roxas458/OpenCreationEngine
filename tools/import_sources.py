#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Import pinned Git trees into a single downstream commit, never merge histories."""
import json
from pathlib import Path, PurePosixPath
import subprocess

ROOT = Path(__file__).resolve().parents[1]
def git(*args, data=None):
    return subprocess.run(["git", *args], cwd=ROOT, input=data, stdout=subprocess.PIPE,
                          check=True).stdout

def entries(tree):
    result = {}
    for entry in git("ls-tree", "-r", "-z", tree).split(b"\0"):
        if not entry:
            continue
        metadata, name = entry.split(b"\t", 1)
        mode, kind, oid = metadata.decode("ascii").split()
        result[name.decode("utf-8")] = (mode, kind, oid)
    return result

def exclusion(name, metadata):
    path = PurePosixPath(name)
    if metadata[1] == "commit":
        return "nested submodule: not imported"
    if path.name == ".gitmodules":
        return "nested submodule configuration: not activated"
    if path.suffix.lower() in {".exe", ".dll", ".so", ".dylib", ".lib", ".a", ".o",
                              ".esm", ".esp", ".esl", ".bsa", ".ba2"}:
        return "compiled binary or game archive/plugin: excluded"
    return None

def main():
    if git("status", "--porcelain").strip():
        raise RuntimeError("Import requires a clean checkout")
    parent = git("rev-parse", "HEAD").decode().strip()
    if (ROOT / "docs/source-import-result.json").exists():
        print("Snapshots already imported; nothing to do")
        return
    if git("ls-tree", "HEAD", "--", "sources").strip():
        raise RuntimeError("Existing sources tree; refusing overwrite")
    # Use the repository owner's existing commit identity for this authorized
    # source-import commit only. The automation remains the Git committer.
    author = git("show", "-s", "--format=%an <%ae>", parent).decode().strip()
    sources = json.loads((ROOT / "docs/sources.json").read_text())
    reports = []
    for source in sources:
        name, pin, prefix = source["repository"], source["revision"], source["directory"]
        print("Importing", name, pin, flush=True)
        git("fetch", "--no-tags", "--depth=1", "https://github.com/" + name + ".git", pin)
        if git("rev-parse", "FETCH_HEAD").decode().strip() != pin:
            raise RuntimeError("Wrong upstream revision")
        expected = entries(pin)
        git("read-tree", "--prefix=" + prefix + "/", pin)
        omitted = []
        removed = []
        for path, meta in expected.items():
            reason = exclusion(path, meta)
            if reason:
                omitted.append({"path": path, "reason": reason, "oid": meta[2]})
                removed.append((prefix + "/" + path).encode() + b"\0")
        if removed:
            git("update-index", "--force-remove", "-z", "--stdin", data=b"".join(removed))
        tree = git("write-tree").decode().strip()
        imported = entries(tree + ":" + prefix)
        retained = {k:v for k,v in expected.items() if not exclusion(k,v)}
        if imported != retained:
            raise RuntimeError("Snapshot verification failed: " + name)
        reports.append({**source, "imported_files": len(imported), "omitted": omitted,
                        "upstream_tree": git("rev-parse", pin + "^{tree}").decode().strip(),
                        "imported_tree": git("rev-parse", tree + ":" + prefix).decode().strip()})
        print("Verified", len(imported), "files;", len(omitted), "excluded", flush=True)
    result = ROOT / "docs/source-import-result.json"
    result.write_text(json.dumps(reports, indent=2) + "\n", encoding="utf-8")
    git("add", "docs/source-import-result.json")
    # Commit the staged snapshots, not the fetched upstream commits.
    git("commit", "--author", author, "-m",
        "0.1.0: import ten attributed upstream source snapshots")
    parents = git("rev-list", "--parents", "-n", "1", "HEAD").decode().split()
    if parents[1:] != [parent]:
        raise RuntimeError("Unexpected upstream history in commit")
    print("Imported source files:", sum(x["imported_files"] for x in reports), flush=True)

if __name__ == "__main__":
    main()
