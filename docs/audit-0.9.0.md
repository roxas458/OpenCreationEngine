# 0.9.0 — Deep Architecture Audit, Stability & Optimization

## Scope and evidence
Targeted static review of OCE integration files, CMake/Cargo configuration, imported public headers, game database schema, scripting, camera, physics scheduling and navigation. This is not a full line-by-line audit of the 16,582 imported files, a successful build, a performance benchmark, or a full license/security review.

| Finding | Source-level remediation |
|---|---|
| Prior manual CI compiled the diagnostic C++ host but omitted the actual Rust runtime and converter | Explicit full build options, ABI export probe and Rust contracts in manual workflow |
| Game callbacks could run on a Bevy worker | NonSend HostThread resource pins snapshot and navigation systems to the main thread |
| First navigation request synchronously loaded all references and rasterized terrain | Land-only database query; one background mesh builder; eight bounded cache entries; no waiting on game thread |
| Partial/capacity-limited Detour results might be consumed | Explicit incomplete-buffer rejection |
| Host startup allocated all reference records even though only selected cell needed | Land-only header validation; diagnostic full loader retains bounded paths |
| Disabled NPCs remained eligible for movement | Excluded ScriptDisabled actors from patrol |
| Nonfinite walk speed could be masked by min | Validate speed before capping |
| Camera toggle could fire while console/menu owned input | Reset experimental camera mode under UI guards |
| Activation was unordered relative to camera control; delayed events could reach stale refs | Papyrus chain after player controls; filter queued events against resident enabled refs; discard during pause/transition |
| Papyrus resident lookup retained unloaded entity IDs | Prune stale entries; VM state remains authoritative |
| Conversion created output directory before validating plugin selection | Validate arguments first |
| Jolt and OpenAL diagnostic dependencies loaded in retail host | Optional OCE_WITH_DIAGNOSTICS=ON, default OFF; OpenAL diagnostic source moved to physics/diagnostics |

## Ownership and limitations
Bevy/wgpu and Rapier own retail graphics and simulation. C++ owns host, read-only data diagnostics and Recast navigation; no duplicate physics is used in retail. SDL remains the platform/process boundary. Jolt and OpenAL Soft can be explicitly compiled for synthetic tests only; this does not implement full game audio. OpenMW/Nifly remain format/mesh diagnostics. TES3MP, actualopenskyrim and OpenSkyrim remain reference snapshots, not working runtime integrations. Keep upstream source and license notices until dependency and file-level audit is complete.

NavCache builds one terrain tile at a time on a worker; zero means unavailable or no route, NPC retries. Main-thread query is bounded, no measured frame improvement asserted. Failed builds stay cached until eviction; destructor joins worker. No live pack modifications supported. This does not resolve authored NAVM, full NPC collision, AI packages, Papyrus coverage, dialogue execution, saves, player avatar or multiplayer.

## Manual validation sequence
On Windows configure with the vcpkg SQLite toolchain, -DOCE_BUILD_RENDERER=ON -DOCE_BUILD_CONVERTER=ON. Run CMake default build, CTest, oce_verify_runtime and oce_renderer_tests. For Jolt/OpenAL tests use -DOCE_WITH_DIAGNOSTICS=ON in a separate build directory. The explicit GitHub workflow is workflow_dispatch only; no automatic build. No compiled release assets are published.

The ABI probe loads the Rust library, checks exported functions and a null-callback rejection without initializing the GPU or loading game assets. It does not validate real callbacks. Retail visual tests still require local converted assets, GPU, camera, streaming, patrol, scripts and shutdown tests. First full compile and test are outstanding. Before public binaries review dependency licenses, toolchain availability and packaging.
