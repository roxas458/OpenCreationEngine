OpenCreationEngine 0.9.2 — experimental Windows x64 validation

Extract the entire archive to a writable folder. Windows 10/11 x64, a supported GPU/driver and Microsoft Visual C++ x64 Redistributable are required (obtain the redistributable from Microsoft). No original Skyrim game data or Microsoft redistributables are bundled.

Open PowerShell in this directory. Use the script only after verifying the package and source. If Windows blocks the downloaded script, review its contents and use Unblock-File on that specific script if you trust it; do not change global execution policy.

1. .\Start-OCE.ps1 -Mode Probe
2. .\Start-OCE.ps1 -Mode Convert -Data "D:\Games\Skyrim Special Edition\Data" -Session "D:\OCE\FirstTest"
   Parent D:\OCE must already exist, FirstTest must not exist.
3. .\Start-OCE.ps1 -Mode Play -Session "D:\OCE\FirstTest"
4. Optional: .\Start-OCE.ps1 -Mode Capture -Session "D:\OCE\FirstTest"

The script selects Tamriel by editor ID and the nearest available LAND tile to grid origin unless you supply -World -X -Y explicitly. This is a data-backed starting candidate, not a verified safe spawn. The renderer must still initialize and stream collision geometry. Low profile default; use -Profile balanced or high on capable hardware. Conversion requires substantial disk space and may require a compatible GPU. Keep original Data read-only; never delete it.

Record whether terrain, textures, models, NPCs, animations, walk controls, collisions, F6 camera, F7 experimental patrol and E interactions actually work. Capture mode is a separate renderer process, not proof of interactive ABI gameplay. Inspect the generated screenshot and JSON report, and send logs from logs/ (review local paths or personal data first). No proprietary game files are needed for bug reports. No successful retail gameplay is claimed.

Source and build information: BUILD-SOURCE.txt, LICENSE, THIRD_PARTY.md and companion corresponding-source artifact in the same GitHub Actions run. Dependency report and SHA256 manifest in this package.
