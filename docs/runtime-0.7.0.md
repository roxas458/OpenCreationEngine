# 0.7.0 — Unified NPC, Animation & AI Systems

The interactive runtime continues to use the imported actor catalog and skeletal GLB clips, authored NPC identity, head/body/outfit and record movement speeds. ActorDrive's existing gait selection remains the only animation policy for locomotion. Existing door and carry interactions remain in the Rust runtime.

New OCE ABI v2 extends the synchronous host entry point with an optional navigation callback. Snapshot structure is unchanged, version bumped. C++ builds a real Recast/Detour walkable polygon mesh from the selected LAND cell, caches up to eight cells (including failures), and returns a bounded complete straight path. The path is cell-local Y-up and no pointers are retained. The host can omit navigation when Recast is disabled. Geometry covers terrain only; no authored NAVM, water/obstacle polygon marking, interiors, off-mesh links, or cross-cell routes.

F7 toggles an experimental patrol, off by default. Eligible resolved composed-body NPCs with record speeds and loaded models can walk an outward leg and back, at most eight near the camera. The patrol owns displacement for those NPCs instead of the old ActorDrive translator. Movement uses Rapier obstacle and terrain support rays and stops on unavailable/steep ground. This is not a full collision-safe character controller; rays cannot replace capsule sweeps. It is not Skyrim AI package scheduling, combat, conversations, follower behavior or persistent simulation. Streamed-out actors reset to authored state when reloaded. Dead actors are excluded from patrol. The player movement controller is unchanged.

F6 switches the experimental third-person follow camera while walking. It offsets the existing first-person camera and shortens the offset at static world obstacles via a Rapier ray. E returns to first person to retain the existing activation/carry ray. V, safe-spawn holds and transitions also reset the view. No visible player avatar or camera-volume collision is provided yet. Existing input/streaming interaction needs actual runtime validation.

Source organization: navigation/terrain.cpp, ai/patrol.rs, renderer/third_person.rs are OCE modules. Minimal upstream hooks register them; original projects and notices remain. No copied upstream history.

## Manual validation

Build as documented in 0.6.0 with the renderer and converter options enabled. Rebuild both C++ host and Rust library together because ABI v1 is incompatible. The added CTest exercises a flat synthetic LAND tile using actual Recast/Detour. It and all runtime changes are uncompiled and untested in this revision. Test NPC spawning and gait clips, F7 patrol around terrain and obstacles, F6 camera against walls, E interaction, frame time, cell unloading, and shutdown using legally owned data. No automatic builds or retail tests were run.
