# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.9.0 — Deep Architecture Audit, Stability & Optimization (development).**

Native C++ host and in-process Rust runtime with Bevy/wgpu, Rapier, converted Skyrim data and experimental Recast terrain navigation. This revision tightens main-thread ABI ownership, bounds navigation work, separates synthetic diagnostics and prepares a manual full renderer/converter build and ABI probe.

See [0.9.0 audit and validation](docs/audit-0.9.0.md), [gameplay](docs/gameplay-0.8.0.md), [runtime](docs/runtime-0.7.0.md), [source registry](docs/sources.json), [THIRD_PARTY.md](THIRD_PARTY.md).

No automatic compilation. Full build, GPU validation and retail gameplay remain unverified. Imported source snapshots and upstream attribution retained. Provide legally owned game data locally.
