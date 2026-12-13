# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.2.0 — Unified Engine Integration (development).**

Ten attributed upstream source snapshots are stored in sources/. See [source registry](docs/sources.json), [import report](docs/source-import-result.json) and [integration audit](docs/integration-0.2.0.md). The root build now selects OpenMW format detection, Recast navigation and nifly model diagnostics, and defines a versioned C++/Rust bridge. Other imported systems remain isolated until their integration boundaries are verified. No playable Skyrim runtime is claimed.

Build locally:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
The Windows validation workflow is manual. The new build is not yet validated. No original game data or executable is required for synthetic tests. New project code is GPL-3.0-or-later; upstream code retains its original licenses and attribution (THIRD_PARTY.md).
