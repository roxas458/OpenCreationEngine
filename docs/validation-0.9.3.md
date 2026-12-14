# 0.9.3 development — First In-Game Validation & Runtime Fixes

The 0.9.2 Windows validation run [49287050503](https://github.com/roxas458/OpenCreationEngine/actions/runs/49287050503) completed successfully and published binary and corresponding-source artifacts. No retail Skyrim session has been observed. 0.9.3 is source-only until the next explicitly requested build.

## Source changes
- New `--cell-header PACK WORLD X Y` preflight decodes LAND without loading or instantiating the diagnostic reference world. Existing full `--cell` remains available for diagnosis.
- The development Windows launcher tries the listed LAND candidates until one passes header validation; explicit coordinates fail rather than silently moving to another cell.
- Conversion checks existing output ancestors by filesystem identity, protecting the original Data folder even with alternative path spelling.
- The fixture contract covers header-only reads even when a diagnostic reference is invalid. New code has not been compiled or run yet. Header validation is not proof of safe spawn, full asset validity or working gameplay.

## First retail test with the existing 0.9.2 package
Use the included **0.9.2** script with its own binaries; the new 0.9.3 launcher expects the new CLI command and must not be copied over the old package.

1. Extract the complete Windows artifact, review README.txt and verify the checksums.
2. Run ` .\Start-OCE.ps1 -Mode Probe ` in PowerShell.
3. Run ` .\Start-OCE.ps1 -Mode Convert -Data "D:\Games\Skyrim Special Edition\Data" -Session "D:\OCE\FirstTest" ` using the actual game path and a new session with an existing parent.
4. Run ` .\Start-OCE.ps1 -Mode Play -Session "D:\OCE\FirstTest" -Profile low `. Note whether terrain, textures, models, movement, collision, actors and animations work separately. If the first cell fails, preserve its logs and try explicit listed coordinates only after inspecting the error.
5. Exit Play normally and optionally run ` .\Start-OCE.ps1 -Mode Capture -Session "D:\OCE\FirstTest" -Profile low `. Capture is separate from the interactive runtime. Retain the actual world.png and benchmark.json if produced.

Report the selected world/grid, hardware, driver, profile, observed results and logs for the failed stage (redact personal paths). Do not share original game resources. Record peak working set and FPS if measured; no memory reduction or visual correctness is claimed without comparable retail measurements.
