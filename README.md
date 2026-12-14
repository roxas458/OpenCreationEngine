<div align="center">

# OpenCreationEngine

### An independent, open-source engine for Bethesda's open worlds

**C++ · Rust · Native Runtime · Open Architecture**

[![Development version](https://img.shields.io/badge/version-0.9.2--experimental-536dfe?style=flat-square)](docs/validation-0.9.2.md)
[![Windows x64 validation](https://github.com/roxas458/OpenCreationEngine/actions/workflows/retail-validation-092.yml/badge.svg?branch=main)](https://github.com/roxas458/OpenCreationEngine/actions/workflows/retail-validation-092.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)](CMakeLists.txt)
[![Rust](https://img.shields.io/badge/Rust-native-000000?style=flat-square&logo=rust)](renderer/)
[![License](https://img.shields.io/badge/license-GPL--3.0--or--later-208b3a?style=flat-square)](LICENSE)

[Overview](#overview) · [Architecture](#architecture) · [Compatibility](#game-compatibility) · [Download](#download) · [Build](#building-from-source) · [Roadmap](#roadmap)

</div>

---

> [!IMPORTANT]
> **Experimental engine under active development.** Version 0.9.1 passed native Windows x64 compilation, nine CTest tests, selected Rust contracts and the ABI v2 probe. Version 0.9.2 prepares the first downloadable retail-validation package. Running the original Skyrim world, completing its campaign and full gameplay compatibility have not yet been demonstrated.

## Overview

OpenCreationEngine (OCE) is an independent effort to build a unified, extensible engine for games built on Bethesda's Gamebryo and Creation Engine technology, beginning with **The Elder Scrolls V: Skyrim Special Edition**.

Rather than developing every subsystem from scratch, OCE integrates suitable components from established open-source projects into a common C++ and Rust architecture. The long-term goal is a standalone native runtime with shared game-data handling, rendering, physics, character systems, scripting and platform services.

The project is not an official Bethesda product, a replacement for purchasing the games, or a finished Skyrim port. It requires locally owned game data and does not distribute original game assets.

### Design principles

- **One runtime:** the interactive renderer and physics simulation run inside the native OCE process.
- **Shared interfaces:** versioned C ABI boundaries connect C++ services with Rust systems.
- **Data-driven worlds:** read and convert original game records and resources instead of recreating maps manually.
- **Incremental integration:** reuse working open-source components, avoid duplicate systems and preserve upstream attribution.
- **Evidence-based development:** distinguish code integration, successful compilation, automated tests and real-game validation.

## Architecture

The C++ host is responsible for startup, data diagnostics and native navigation. Rust owns the interactive Bevy/wgpu rendering, Rapier simulation and streaming. The offline converter is a separate executable. The ABI publishes authoritative player and camera state and exposes an optional navigation callback.

```mermaid
flowchart TD
    A["Locally owned Skyrim SE Data"] --> B["Offline converter"]
    B --> C["SQLite world records / GLB / KTX2"]
    C --> D["OpenCreationEngine host — C++20"]
    D <-->|"Runtime ABI v2"| E["Native Rust runtime"]
    D --> F["Recast / Detour navigation"]
    E --> G["Bevy / wgpu rendering"]
    E --> H["Rapier physics"]
    E --> I["World streaming and actors"]
    E --> J["Papyrus / Luau gameplay"]
    F -. "Navigation callback" .-> E
```

### Engine systems

| Subsystem | Current implementation | Development status |
| :--- | :--- | :--- |
| Native host | C++20, SDL3, Rust C ABI v2 | Compiled and ABI probe passed in 0.9.1 |
| Plugin data | ESM / ESP / ESL through the imported converter | Retail conversion pending |
| Archives | BSA conversion | Retail conversion pending |
| Meshes and textures | Nifly diagnostics; GLB and KTX2 runtime assets | Visual validation pending |
| World data | SQLite, CELL, WRLD, LAND and REFR | Synthetic contracts passed |
| Graphics | Bevy and wgpu | Compiled; retail rendering pending |
| Physics | Rapier and player controller | Runtime validation pending |
| Navigation | Recast / Detour terrain mesh, bounded cache | Synthetic contracts passed |
| Actors and animation | Imported actor catalog and skeletal clips | Retail validation pending |
| NPC behavior | Optional local terrain patrol | Experimental; not original AI packages |
| Camera | First-person and experimental third-person follow | No visible player avatar yet |
| Scripting | Limited Papyrus / Luau host, event queue | Selected contracts passed; limited script coverage |
| Quests and inventory | Shared diagnostic state and record access | Partial; no campaign or full inventory UI |
| Dialogue | DIAL and INFO metadata | Original dialogue execution pending |
| Multiplayer | Research and architectural goal | Not implemented |

### Technology stack

| Technology | Role |
| :--- | :--- |
| C++20 / Rust | Native host and runtime |
| CMake / Cargo | Build and dependency integration |
| Bevy / wgpu | ECS and graphics |
| Rapier | Interactive physics |
| SQLite / rkyv | Converted game records |
| Recast / Detour | Terrain navigation |
| SDL3 | Platform, process and dynamic library services |
| Papyrus / Luau | Limited scripting integration |
| Nifly / OpenMW formats | Mesh and plugin diagnostics |

## Game compatibility

A common architecture does not mean every game is currently supported. The first target is Skyrim SE; other profiles remain research targets until their resources and mechanics receive dedicated implementations.

| Game | Support level |
| :--- | :--- |
| The Elder Scrolls V: Skyrim Special Edition | Primary target — first retail validation pending |
| The Elder Scrolls V: Skyrim (original) | Header inspection profile |
| The Elder Scrolls IV: Oblivion | Header inspection profile |
| The Elder Scrolls III: Morrowind | Header inspection profile |
| Fallout 3 | Header inspection profile |
| Fallout: New Vegas | Header inspection profile |
| Fallout 4 | Header inspection profile |

Windows x64 is the first validation platform. Linux, macOS, Android and iOS are future investigation targets, not supported releases.

## Download

**0.9.2 Windows x64:** [successful validation run and downloadable artifacts](https://github.com/roxas458/OpenCreationEngine/actions/runs/49287050503). The next source-only milestone is [0.9.3 development](docs/validation-0.9.3.md); it has not yet been built or tested against retail data.

The experimental Windows x64 package is produced by the [0.9.2 validation workflow](https://github.com/roxas458/OpenCreationEngine/actions/workflows/retail-validation-092.yml). Open a **successful** run and look for the following artifacts:

| Artifact | Contents |
| :--- | :--- |
| OpenCreationEngine-0.9.2-Windows-x64 | Native executables, DLLs, launch script, dependency report and checksums |
| OpenCreationEngine-0.9.2-corresponding-source | Exact project revision, vendored dependency source and build information |

Artifacts are temporary GitHub Actions downloads, not stable public releases. GitHub sign-in may be necessary. Download availability is established only once packaging and upload succeed.

**Requirements:** Windows 10/11 x64, Microsoft Visual C++ x64 Redistributable, compatible graphics hardware and drivers, a legally owned Skyrim Special Edition installation, and sufficient disk space for converted assets. No minimum GPU, RAM or storage figures have been validated.

## Quick start

Extract the complete Windows package into a writable directory and open PowerShell there. Review the included README.txt and verify the package before executing the script.

**1. Check native runtime compatibility**

```powershell
.\Start-OCE.ps1 -Mode Probe
```

**2. Convert your local game assets**

```powershell
.\Start-OCE.ps1 -Mode Convert -Data "D:\Games\Skyrim Special Edition\Data" -Session "D:\OCE\FirstTest"
```

Use your actual Skyrim Data path. The parent D:\OCE must already exist, and FirstTest must not exist. The script validates the source and writes a separate converted pack.

**3. Start the experimental interactive runtime**

```powershell
.\Start-OCE.ps1 -Mode Play -Session "D:\OCE\FirstTest" -Profile low
```

The script selects an available Tamriel LAND cell unless explicit world and grid coordinates are supplied. A valid cell is not a guarantee of safe player placement or successful rendering.

**4. Collect visual test evidence (optional)**

```powershell
.\Start-OCE.ps1 -Mode Capture -Session "D:\OCE\FirstTest" -Profile low
```

Capture mode requests a screenshot and a benchmark report. It runs separately from the interactive ABI session. Logs are written to the package's logs directory.

### Streaming profiles

| Profile | Initial cell radius | Estimated streaming allowance |
| :--- | ---: | ---: |
| Low | 1 | 768 MiB |
| Balanced | 2 | 1,536 MiB |
| High | 3 | 3,072 MiB |

These are streaming budgets, not total RAM or VRAM limits. Low disables selected distant detail and grass. Actual performance depends on hardware and must be measured.

### Experimental controls

| Key | Function |
| :--- | :--- |
| F6 | Toggle experimental third-person camera |
| F7 | Toggle experimental local NPC patrol |
| E | Existing interaction; returns camera to first person |
| V | Switch walk / noclip mode |

These controls are exposed by the integrated code and still need validation on original game data. For more details, see [runtime controls](docs/runtime-0.7.0.md).

## Building from source

For the currently validated desktop configuration, use Visual Studio with C++ tools, CMake 3.20 or newer, Git, Python 3.11 or newer, vcpkg SQLite and the pinned Rust 1.98.1 toolchain. The renderer and converter are explicit opt-in build targets.

```powershell
git clone https://github.com/roxas458/OpenCreationEngine.git
cd OpenCreationEngine

rustup toolchain install 1.98.1 --profile minimal
& "$env:VCPKG_INSTALLATION_ROOT/vcpkg.exe" install sqlite3:x64-windows-static-md

$prefix = Join-Path $env:VCPKG_INSTALLATION_ROOT 'installed/x64-windows-static-md'
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static-md "-DSQLite3_LIBRARY=$prefix/lib/sqlite3.lib" "-DSQLite3_INCLUDE_DIR=$prefix/include" -DOCE_BUILD_RENDERER=ON -DOCE_BUILD_CONVERTER=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure --timeout 120
cmake --build build --config Release --target oce_verify_runtime --parallel 1
cmake --build build --config Release --target oce_renderer_tests --parallel 1
```

Set VCPKG_INSTALLATION_ROOT to your installed vcpkg directory first. The exact CI configuration is in [windows-validation.yml](.github/workflows/windows-validation.yml). The optional Jolt/OpenAL diagnostic targets can be enabled in a separate build using -DOCE_WITH_DIAGNOSTICS=ON.

Ordinary source or documentation pushes do not trigger compilation. Validation is started manually or through a dedicated request marker.

## Repository layout

```text
OpenCreationEngine/
├── ai/                   NPC patrol logic
├── apps/                 CLI and native runtime entry points
├── bridge/               Rust plugin-header ABI
├── engine/               Core, world data and runtime services
├── gameplay/             Records, events and gameplay commands
├── include/oce/          Public C++ and C ABI headers
├── navigation/           Recast / Detour terrain navigation
├── packaging/windows/    Windows package and launch scripts
├── physics/              Optional physics and audio diagnostics
├── renderer/             Rust runtime integration and camera
├── sources/              Attributed upstream source snapshots
├── tests/                Native contract tests
├── tools/                Integration and source audit utilities
└── docs/                 Architecture and validation history
```

The sources directory is a transitional integration workspace. Reusable code is gradually adapted to the common architecture; retained libraries and notices will not be removed without checking dependencies and applicable licenses.

## Upstream projects

OCE acknowledges the developers of every imported project. The upstream implementations are not original OCE work.

| Project | Role in OCE |
| :--- | :--- |
| [Mudcrab](https://github.com/Mudcrab-Team/mudcrab) | Skyrim conversion, renderer and runtime foundation |
| [OpenMW](https://github.com/OpenMW/openmw) | Format diagnostics and engine reference |
| [Nifly](https://github.com/ousnius/nifly) | NIF mesh diagnostics |
| [Recast Navigation](https://github.com/recastnavigation/recastnavigation) | Navigation mesh and pathfinding |
| [SDL](https://github.com/libsdl-org/SDL) | Native platform services |
| [Jolt Physics](https://github.com/jrouwe/JoltPhysics) | Optional synthetic physics diagnostics |
| [OpenAL Soft](https://github.com/kcat/openal-soft) | Optional audio diagnostics |
| [TES3MP](https://github.com/TES3MP/TES3MP) | Reference for future multiplayer research |
| [actualopenskyrim](https://github.com/Force67/actualopenskyrim) | Engine research reference |
| [OpenSkyrim](https://github.com/maximegmd/OpenSkyrim) | Engine research reference |

For pinned revisions and original licenses, see [source registry](docs/sources.json) and [third-party attribution](THIRD_PARTY.md).

## Roadmap

| Milestone | Objective |
| :--- | :--- |
| 0.2–0.4 | Source integration, native core and world data |
| 0.5–0.6 | Renderer, physics and in-process ABI |
| 0.7–0.8 | Experimental NPC navigation, camera and gameplay |
| 0.9.0 | Architecture audit and validation preparation |
| 0.9.1 | First successful Windows x64 compilation and selected tests |
| **0.9.2** | **Downloadable validation package and first retail world testing** |
| Next | Resolve real-world conversion, graphics, collision and input defects |
| Future | Player avatar, dialogue, quest compatibility, persistence and mod support |
| Long-term | Additional game profiles, platforms and cooperative multiplayer research |

The version number is a development milestone, not a percentage of game compatibility. A 1.0 release will require evidence from actual runtime tests, not just a successful build.

## Documentation

| Document | Description |
| :--- | :--- |
| [0.9.2 Retail validation](docs/validation-0.9.2.md) | Package, local conversion and first boot |
| [0.9.1 Build validation](docs/validation-0.9.1.md) | First build and diagnostic corrections |
| [0.9.0 Architecture audit](docs/audit-0.9.0.md) | Stability and dependency decisions |
| [Gameplay systems](docs/gameplay-0.8.0.md) | Script, quest, inventory and event limitations |
| [NPC and navigation](docs/runtime-0.7.0.md) | AI, terrain navigation and camera |
| [Native runtime integration](docs/runtime-0.6.0.md) | C++ / Rust runtime boundary |
| [Rendering and streaming](docs/rendering-0.5.0.md) | Graphics and resource streaming |
| [Game data](docs/game-data-0.4.0.md) | Original records and resource conversion |

Historical documentation describes the relevant revision; current validation instructions take precedence where commands have changed.

## Contributing and reporting issues

Reproducible bug reports are particularly useful during the first retail validation phase. Include the OCE commit, platform, CPU/GPU, driver version, selected profile, reproduction steps and relevant logs. Include screenshots only when they were produced by the actual runtime. Review logs for personal paths or other sensitive information before uploading them.

Do not upload original game archives, commercial assets, crash dumps containing private information, or other material you are not authorized to share.

[Report an issue](https://github.com/roxas458/OpenCreationEngine/issues) · [View validation runs](https://github.com/roxas458/OpenCreationEngine/actions)

## License

New OCE code is licensed under GPL-3.0-or-later; imported components retain their original licenses, authorship and notices. See [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md). Distribution requires compliance with the applicable component and dependency licenses.

OpenCreationEngine is an independent community project and is not affiliated with Bethesda Game Studios or ZeniMax Media. Game names and trademarks belong to their respective owners.

---

<div align="center">

**OpenCreationEngine**  
*One architecture. New possibilities for classic open worlds.*

Maintained by [roxas458](https://github.com/roxas458).

</div>
