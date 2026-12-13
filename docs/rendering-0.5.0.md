# 0.5.0 — Unified 3D Rendering & World Streaming

The downstream oce_renderer entry point calls the actual imported Mudcrab engine::run using its Bevy/wgpu renderer, GLB/KTX2 loading, terrain, camera, cell streaming, LOD and asset residency mechanisms. It does not implement a second renderer. The original workspace is retained; an explicit binary target is added to its engine Cargo manifest. Original upstream copyright and license remain unchanged.

The native C++ oce_runtime selects a real exterior cell from the same converted schema-9 database, runs the converter's full integrity check and launches oce_renderer using SDL process arguments without a shell. The renderer uses the same pack and world coordinates. This is a staged subprocess boundary: the Rust renderer still owns its ECS, physics and window; C++ World/Jolt/SDL state is not synchronized or embedded. It is not yet a unified in-process runtime. The Rust backend uses the existing camera and movement controls.

## Streaming profiles

| Profile | Requested cell radius | Estimated streaming allowance | Queue | Upload MiB/frame | Concurrent scene jobs |
|---|---:|---:|---:|---:|---:|
| low | 1 | 768 MiB | 64 | 4 | 8 |
| balanced | 2 | 1536 MiB | 128 | 8 | 16 |
| high | 3 | 3072 MiB | 256 | 16 | 32 |

The adaptive upstream controller may adjust effective streaming behavior. These are estimated admission budgets, not hard total RAM or VRAM caps. Low disables grass and distant object/tree LOD; near models and terrain remain enabled. The other profiles retain upstream defaults. No measured performance improvement is claimed.

## Manual desktop build

Use CMake, C++20, SQLite development libraries, platform SDKs and Rust 1.98.1. On Windows use the existing vcpkg SQLite toolchain. Configure with -DOCE_BUILD_RENDERER=ON -DOCE_BUILD_CONVERTER=ON. Then:

    cmake --build build --config Release --target oce_visual
    cmake --build build --config Release --target oce_renderer_tests

The Cargo binaries are in build/converter-cargo/release; oce_runtime is in the usual CMake configuration directory. No renderer or converter build runs on push.

## First retail world validation

Convert a local legally owned Skyrim SE Data directory using the 0.4.0 conversion command. Keep the pack outside Git. Then list worldspace IDs with --worldspaces and select an existing exterior CELL with --cell. Launch:

    oce_runtime --play-skyrim RENDERER CONVERTER PACK WORLD_ID GRID_X GRID_Y balanced

For repeatable evidence, use a new report directory with an existing parent outside the pack:

    oce_runtime --capture-skyrim RENDERER CONVERTER PACK WORLD_ID GRID_X GRID_Y low NEW_REPORT_DIR

The capture config requests 120 warmup frames and 300 measured frames, benchmark.json and world.png from the upstream benchmark/capture system. The native caller fails if either output is missing or empty. The visual test still requires inspection of the image and report: process exit and files alone do not prove that the correct scene rendered. Do not treat it as Skyrim gameplay validation. No real-data or GPU run performed for this version.

## Remaining work

Unify renderer state with the native data model, select one physics/window implementation, validate texture/material coverage, camera and streaming on retail packs, measure RAM/VRAM, and migrate reviewed source modules while retaining licenses. Other game profiles are not supported by this renderer yet.
