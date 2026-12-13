# 0.9.1 — First Unified Engine Validation Build

Windows x64 validation candidate, not a released or proven playable engine. The first run is requested via a dedicated marker path; ordinary pushes do not trigger builds. The manual workflow remains available for retries.

The workflow checks source paths, configures CMake with SQLite and the pinned Rust toolchain, builds the native host, executes CTest, builds the converter and actual renderer library and CLI, probes exported ABI symbols without a GPU, then runs the Rust contract tests. Each stage must succeed. Inspect the Actions log before claiming success. No proprietary game data is used. No public binary release is created.

Expected Windows binaries after successful build:
- build/Release/oce_runtime.exe
- build/Release/oce.exe
- build/cargo/release/oce_bridge.dll
- build/converter-cargo/release/engine.dll
- build/converter-cargo/release/oce_renderer.exe
- build/converter-cargo/release/converter.exe

The initial source correction switches the Bevy app's non-send resource insertion to the API already used in its Papyrus plugin. This has not yet been compiler-verified. Retail validation requires a local legally owned Skyrim SE Data directory and actual GPU/display. See docs/rendering-0.5.0.md and docs/runtime-0.6.0.md for conversion and launch arguments. The game is not yet a playable campaign; other games are not supported beyond header inspection.
