# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.4.0 — Unified Game Data & World Loading (development).**

Ten attributed upstream source snapshots reside in sources/. The root C++/Rust build combines native subsystem adapters. The Skyrim data path uses the pinned converter and a native read-only SQLite world loader, including exterior CELL/WRLD, LAND and reference diagnostics. A 2D cell preview and loose NIF geometry extraction are provided; no playable Skyrim or textured world rendering is claimed.

See [game data documentation](docs/game-data-0.4.0.md), [native runtime](docs/runtime-0.3.0.md), [integration audit](docs/integration-0.2.0.md), and [source registry](docs/sources.json).

Build manually with CMake, C++20, Cargo and SQLite development libraries. See the platform instructions in the game data documentation. Run CTest after building. No new build or retail validation has been completed. New code GPL-3.0-or-later; upstream licenses remain intact (THIRD_PARTY.md).
