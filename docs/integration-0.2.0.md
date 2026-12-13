# 0.2.0 integration audit

The ten imported trees contain 16,582 tracked files, 13,631 distinct Git blob IDs, 2,951 repeated blob occurrences and 127 blob IDs shared across projects. OpenMW/TES3MP share 126 exact blobs. This is a complete tree-level inventory, NOT a line-by-line code/security/license review. Reproduce using python tools/audit_sources.py. Do not remove duplicates based on hash alone; separate builds may depend on their paths.

| Source | Selected boundary | Status |
|---|---|---|
| OpenMW | components/esm/format.cpp and headers; TES3/TES4 recognition | compiled into oce_core by CMake |
| Recast | heightfield rasterization / compact walkable spans | linked by CMake; synthetic smoke test |
| nifly | NifFile::Load/IsValid | linked by CMake; diagnostic CLI |
| Mudcrab | Rust workspace, converter, Bevy renderer, Luau/SQLite | isolated; not linked yet |
| actualopenskyrim | BSCore/NiMain/NiSystem, native Linux layer | reference; not linked |
| OpenSkyrim | premake and incomplete networking dependencies | reference; not linked |
| TES3MP | OpenMW fork, RakNet and SDL2 dependencies | reference; not linked |
| Jolt | optional physics candidate; competing with Bullet/Rapier | deferred |
| SDL3 | platform candidate; not ABI-compatible with SDL2 | deferred |
| OpenAL Soft | audio candidate; LGPL and Apache data obligations | deferred |

The build uses a C++20 core and a new dependency-free Rust cdylib. Its versioned C ABI transfers fixed-width scalars and a borrowed read-only buffer; no allocations cross the boundary. The ABI is not yet a binding to Mudcrab. CMake drives Cargo and C++ targets; the upstream source snapshots are untouched. Only host desktop builds are defined; cross compilation and packaging are deferred.

Game profiles select TES3 (16 bytes), Oblivion TES4 (20 bytes), or later TES4 (24 bytes) header layouts. This is only first-record structural validation; does not identify a game from TES4 magic alone, parse all records, decompress data, or validate gameplay.

## Licensing
Root GPLv3 license applies to new code; preserve individual upstream notices. OpenMW and nifly are GPL components; Recast zlib. OpenSkyrim GPL-3.0-or-later is explicit in LICENSE. OpenAL Soft LGPL-2.0-or-later plus Apache-2.0 HRTF data. SDL zlib, Jolt MIT. Imported assets and vendor directories require a separate file-level rights review before binary distribution. No new redistribution claim is made. Do not distribute proprietary Skyrim assets.

## Local build (desktop)
Requires CMake 3.20+, a C++20 compiler and Cargo/Rust. No network crates required for the new bridge.
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
python tools/audit_sources.py
```
For a minimal C++ build use -DOCE_WITH_RUST=OFF -DOCE_WITH_NIFLY=OFF -DOCE_WITH_RECAST=OFF. Full builds and tests have not been executed for this revision. Manual Windows workflow only; no push-triggered compilation.
