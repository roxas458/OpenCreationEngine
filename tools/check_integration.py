#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Static integration gates only; not a compiler or gameplay test."""
from pathlib import Path
import re
import tomllib

ROOT = Path(__file__).resolve().parents[1]
def read(p):
    return (ROOT / p).read_text(encoding="utf-8")
def require(ok, message):
    if not ok:
        raise SystemExit(message)
def main():
    cmake=read("CMakeLists.txt")
    for p in re.findall(r"(?:sources|engine|renderer|physics|navigation|tests|apps)/[A-Za-z0-9_./-]+\.(?:cpp|rs)", cmake):
        require((ROOT/p).is_file(), "missing CMake input: "+p)
    engine=ROOT/"sources/mudcrab/crates/engine"
    manifest=tomllib.loads((engine/"Cargo.toml").read_text())
    for target in manifest.get("bin", []):
        if "path" in target:
            require((engine/target["path"]).is_file(), "missing Rust entry point")
    for p in re.findall(r'#\[path = "([^"]+)"\]',(engine/"src/lib.rs").read_text()):
        require((engine/"src"/p).is_file(), "missing Rust module: "+p)
    header=read("include/oce/runtime_state.h")
    rust=read("renderer/session.rs")
    require(re.search(r"OCE_RUNTIME_ABI (\d+)u",header).group(1)==re.search(r"const ABI:u32=(\d+)",rust).group(1),"ABI version mismatch")
    toolchain=tomllib.loads(read("sources/mudcrab/rust-toolchain.toml"))["toolchain"]["channel"]
    require("+"+toolchain in cmake, "Cargo pin mismatch")
    workflow=read(".github/workflows/windows-validation.yml")
    require("workflow_dispatch:" in workflow and not re.search(r"^\s*(push|pull_request):",workflow,re.M),"unexpected automatic build")
    require("oce_verify_runtime" in workflow and "oce_renderer_tests" in workflow,"manual workflow omits real runtime validation")
    require("engine/audio.cpp" not in cmake,"stale diagnostic source")
    print("Static integration gates passed; compilation not performed.")
if __name__=="__main__":
    main()
