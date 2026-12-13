# OpenCreationEngine

An independent open-source Creation Engine reimplementation targeting Skyrim Special Edition.

**0.1.0 — Unified Multi-Source Engine Architecture (source assembly stage).**

The project collects pinned, attributed source snapshots from ten upstream projects in a single repository. Each retains its original license and copyright. No upstream commit histories are merged. The original source revisions, intended roles and license notes are listed in [docs/sources.json](docs/sources.json).

The snapshot import is a one-time GitHub Actions operation, not a build. When successful, [docs/source-import-result.json](docs/source-import-result.json) records exact imported trees, file counts and exclusions. No proprietary game data or compiled upstream executables are intentionally imported. Nested submodules and compiled binaries are excluded; their locations are recorded. The upstream directories are separate source trees, **not an integrated or playable engine yet**.

## Integration strategy

- OpenMW: world and ESM4/BSA components.
- Mudcrab: conversion and renderer research/reuse.
- actualopenskyrim and OpenSkyrim: runtime compatibility research.
- TES3MP: networking.
- Nifly, Jolt, Recast, SDL3 and OpenAL Soft: dedicated subsystems.

Select compatible implementations after auditing APIs, dependencies and per-file licenses. Define the shared data model before linking modules. Do not copy duplicate engines into one executable. No compilation or gameplay validation has occurred in this new repository. Builds will be manual.

## License and attribution

New project code: GPL-3.0-or-later. Imported code remains under its original terms, including any file-specific licenses and third-party notices. See [THIRD_PARTY.md](THIRD_PARTY.md). Original game data must be supplied by a legally owned copy of Skyrim SE. No affiliation with Bethesda or any upstream project is claimed.
