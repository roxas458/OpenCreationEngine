# 0.9.2 — First Retail World Boot & Runtime Validation

0.9.1 run 49144129925 succeeded: nine CTest tests, the selected Rust contracts and ABI v2 probe. The previous Release link selected vcpkg's debug SQLite; this workflow explicitly selects the release library. The fix needs a new build to confirm.

0.9.2 prepares a downloadable Windows x64 validation package after full compile and tests, stages six native binaries, checks imported DLLs, runs the staged ABI probe, records checksums and includes local conversion/launch scripts and diagnostic logs. The corresponding source is uploaded first in a companion artifact: exact Git revision, Cargo vendored sources, SQLite source and recipe, dependency notices. No proprietary game data or Microsoft system DLLs are bundled. This is a validation artifact, not a public release or a completed license audit.

The workflow is manually dispatchable, or triggered by the specific 0.9.2 request marker. Ordinary code pushes do not trigger it. Artifacts expire after 30 days.

## Local validation

Download the binary artifact from the successful Actions run, extract, read README.txt and use Start-OCE.ps1. The script runs the ABI probe, checks Skyrim.esm, invokes the original converter and integrity check, selects a Tamriel LAND candidate from actual converted records, and launches the native in-process session. Override World, X, Y and Profile if needed. The chosen tile is not guaranteed to be safe or visually representative.

Capture mode requests an actual screenshot and benchmark JSON in a new log directory. The interactive mode records runtime output. No Skyrim retail files are available to CI; the real conversion, GPU rendering, character controls, NPC and collision behavior must be tested on a machine with local game data. Do not infer success from a compiled package. The script writes no data to the original game directory. Review diagnostics for local paths before sharing. No gameplay defects are claimed fixed without evidence.

The package script requires an installed Microsoft VC++ x64 redistributable on the target machine. Dependency inspection checks direct PE imports against the package and runner System32, not every dynamic runtime or GPU driver requirement. Full dependency/license review and retail QA remain necessary before a public release.
