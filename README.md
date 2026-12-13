# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.6.0 — Unified Physics, Character & Runtime Integration (development).**

Ten attributed upstream projects remain under sources/. The interactive Skyrim runtime now has an in-process Rust library entry point with a versioned player/camera state callback into C++. The existing Bevy/wgpu and Rapier systems own world simulation; Jolt is diagnostic-only. Converter and benchmark capture remain separate tools. Third-person camera and complete gameplay state integration are not implemented yet.

See [runtime integration](docs/runtime-0.6.0.md), [rendering](docs/rendering-0.5.0.md), [game data](docs/game-data-0.4.0.md), [source registry](docs/sources.json) and [THIRD_PARTY.md](THIRD_PARTY.md).

No automatic compilation; no new build or retail validation has been completed. Use locally owned game data. New code GPL-3.0-or-later; upstream licenses preserved.
