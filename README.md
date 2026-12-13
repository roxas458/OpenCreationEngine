# OpenCreationEngine

Independent open-source multi-game engine reimplementation, targeting Skyrim Special Edition first.

**0.8.0 — Unified Quest, Dialogue & Scripting Systems (development).**

The in-process native runtime combines Bevy/wgpu, Rapier, converted Skyrim data and Recast/Detour terrain navigation. The new gameplay module connects the limited sandboxed Papyrus host to a bounded activation/trigger event bus, read-only canonical quest/dialogue/package records, shared diagnostic quest state and inventory counts. Original dialogue execution, full quest scripting, authored AI packages and retail gameplay remain incomplete.

See [0.8.0 gameplay](docs/gameplay-0.8.0.md), [0.7.0 runtime](docs/runtime-0.7.0.md), [0.6.0 runtime](docs/runtime-0.6.0.md), [source registry](docs/sources.json), [THIRD_PARTY.md](THIRD_PARTY.md).

No automatic compilation; no new desktop build or retail validation completed. Supply legally owned game assets locally. Original upstream licenses and attribution remain intact.
