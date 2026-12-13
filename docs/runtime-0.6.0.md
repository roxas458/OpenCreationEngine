# 0.6.0 — Unified Physics, Character & Runtime Integration

Interactive --play-skyrim now loads the actual Rust engine library (engine.dll / libengine.so / libengine.dylib) and calls its synchronous main-thread entry point. The converter check remains a separate offline process; --capture-skyrim retains the separate executable for automated GPU evidence. The Rust library owns Bevy/wgpu, the interactive window, Rapier physics, streaming, player control and world interaction. Jolt is retained only for the existing synthetic diagnostic scene and smoke test. No second physics simulation is instantiated for retail play.

The new versioned C ABI publishes a read-only authoritative frame snapshot after Bevy's main update, including active world, interior, sequence, player position and camera position. Exterior coordinates restore the floating origin; interiors are local. Noclip reports camera position rather than a physical body. The C++ SessionState validates version, size, sequence and finiteness. It does not duplicate physics or write player transforms. This is a one-way state bridge, not yet full gameplay/ECS synchronization. The library remains loaded until process exit; only one Winit session per process is allowed. No callback may retain its borrowed pointer.

The imported WorldPlayerPlugin starts in Walk mode, waits for safe placement on streamed collision geometry, supplies first-person camera and movement, and uses the existing E door interaction and supported carry system. V toggles walk/noclip, F3 releases cursor. A click recaptures it. These are existing upstream features exposed by the integrated interactive path, not newly verified gameplay. Third-person view with animated player representation and camera obstacle avoidance is still missing upstream; it is deliberately not simulated as a misleading camera offset. Full object activation, inventory, combat, and all NPC behaviors remain out of scope.

## Structure
Shared renderer profile policy and the in-process host now live in renderer/. The Jolt diagnostic is under physics/diagnostics/. The two imported engine files and manifest are patched only at the runtime boundary. No bulk deletion or move of upstream source trees. Retain all upstream copyright and license notices.

## Manual validation
Configure as 0.5.0 with -DOCE_BUILD_RENDERER=ON -DOCE_BUILD_CONVERTER=ON. Build oce_visual; the Rust target now emits the library as well as oce_renderer executable. Then run:

    oce_runtime --play-skyrim ENGINE_LIBRARY CONVERTER PACK WORLD_ID GRID_X GRID_Y balanced

For Windows, ENGINE_LIBRARY is build/converter-cargo/release/engine.dll. For Linux use libengine.so, macOS libengine.dylib. The actual generated name is subject to platform toolchain. Use a valid converted pack; first run requires GPU/display. The C++ session ABI tests and Rust coordinate/layout tests are added but not executed. The benchmark capture still uses oce_renderer, not the library. Build and verify ABI exports, startup, movement, door transitions, cell rebasing, shutdown and memory behavior before claiming interactive compatibility. No automatic builds or retail tests have been run.
