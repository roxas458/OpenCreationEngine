# 0.4.0 — Unified Game Data & World Loading

The pinned Mudcrab converter already reads Skyrim ESM/ESP/ESL plugins and BSA archives and projects records into schema 9 of skyrim_world.db. OCE uses that implementation through the existing subprocess boundary; it does not implement a second ESM/BSA parser. The optional explicit plugin list is forwarded to the converter. Converter success and its full pack check are required by the preparation command; opening an existing pack for diagnostics does not itself rerun that check.

Native oce_data opens the database read-only via SQLite, checks the exact pinned schema version, lists WRLD IDs, counts winning projected records, and loads one exterior CELL by worldspace ID and grid. A LAND-bearing cell wins the same selection ordering as the upstream engine. REFR metadata includes internal IDs, base IDs, authored position, rotation, scale, header flags and optional static model name. Internal IDs are pack-local, not globally stable multiplayer identifiers. All references are diagnostic entities, including disabled ones; no enable-parent resolution or game logic yet.

LAND VHGT decoding follows the documented upstream algorithm: a 33x33 grid of signed deltas, row origins accumulated independently, scaled by eight. Missing LAND remains absent. Creation coordinates are mapped to runtime Y-up (x,z,-y); source rotations are retained, not applied. The 2D SDL preview shows a height-color map and markers, not textured 3D terrain. Nifly reads local NIF shape vertices and indexed triangles; no node transforms, skinning, materials or BSA-to-NIF geometry binding yet. The converter produces GLB/KTX2; a native GLB renderer remains to be integrated.

## Build and use

Install SQLite development headers and library (Linux: libsqlite3-dev; Windows: vcpkg sqlite3:x64-windows-static-md with its CMake toolchain). OCE_WITH_GAME_DATA=OFF disables the new module. The existing pinned converter is optional; configure -DOCE_BUILD_CONVERTER=ON and build --target oce_converter. No auto build is enabled.

```text
oce_runtime --convert-skyrim CONVERTER DATA NEW_SESSION [PLUGINS]
oce_runtime --worldspaces NEW_SESSION/pack
oce_runtime --records NEW_SESSION/pack
oce_runtime --cell NEW_SESSION/pack WORLD_ID GRID_X GRID_Y
oce_runtime --view-cell NEW_SESSION/pack WORLD_ID GRID_X GRID_Y
oce mesh-nif LOOSE_MODEL.nif
```

WORLD_ID is a decimal pack-internal ID from --worldspaces. Grid values are signed decimals. Use legally obtained game data, keep converted data local. The new CTest builds a synthetic SQLite fixture; it covers cell precedence, missing cells and LAND, signed height deltas, object metadata and coordinate conversion. Retail validation, full compilation and actual display remain unverified.

## Provenance
Mudcrab pinned snapshot: converter/src/esm/exporter.rs, converter/src/esm/cell_cache.rs, engine/src/world/database.rs, shared/src/coordinates.rs and shared world-database-schema-version.txt. Nifly: include/NifFile.hpp, Geometry.hpp and Object3d.hpp. All upstream files remain intact; new game data code is in engine/ and include/oce/. No bulk move of source trees yet.
