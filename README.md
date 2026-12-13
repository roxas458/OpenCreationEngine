# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.3.0 — Unified Native Runtime (development).**

Ten attributed upstream source snapshots reside in sources/. OpenMW format detection, Recast and nifly diagnostics, and the C++/Rust bridge are retained. The new native runtime target links SDL3, Jolt and OpenAL Soft and provides a synthetic scene and converter integration. No playable Skyrim runtime is claimed.

See [runtime documentation](docs/runtime-0.3.0.md), [integration audit](docs/integration-0.2.0.md) and [source registry](docs/sources.json).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Builds are manual. New code is GPL-3.0-or-later; upstream code retains its original terms (THIRD_PARTY.md). No proprietary game assets are required for synthetic tests.
