# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.5.0 — Unified 3D Rendering & World Streaming (development).**

Ten attributed upstream snapshots reside in sources/. The root C++/Rust build combines native subsystem adapters and a read-only world loader. The opt-in oce_renderer target reuses the actual imported Bevy/wgpu renderer with native GLB/KTX2 and streaming code; oce_runtime performs pack validation and launches that backend. This is still a subprocess integration, not one unified simulation.

See [3D rendering and manual build](docs/rendering-0.5.0.md), [game data](docs/game-data-0.4.0.md), [native runtime](docs/runtime-0.3.0.md), [source registry](docs/sources.json) and [THIRD_PARTY.md](THIRD_PARTY.md).

No automatic compilation. No new desktop build, GPU validation or Skyrim gameplay test has been completed. New code GPL-3.0-or-later; original upstream licenses and attribution remain intact. Supply legally owned game assets locally.
