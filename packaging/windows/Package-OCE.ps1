# SPDX-License-Identifier: GPL-3.0-or-later
[CmdletBinding()]
param([Parameter(Mandatory)][string]$BuildDir,[Parameter(Mandatory)][string]$OutputDir)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$build = (Resolve-Path $BuildDir).Path
$out = [IO.Path]::GetFullPath($OutputDir)
if (Test-Path $out) { throw "Use a new packaging directory" }
$bin = Join-Path $out 'bin'
$source = Join-Path $out 'source'
New-Item -ItemType Directory -Path $bin,$source | Out-Null
$sha = (& git -C $repo rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $sha -notmatch '^[a-f0-9]{40}$') { throw 'Cannot identify source commit' }
$paths = @('Release/oce_runtime.exe','Release/oce.exe','cargo/release/oce_bridge.dll','converter-cargo/release/engine.dll','converter-cargo/release/oce_renderer.exe','converter-cargo/release/converter.exe')
foreach ($rel in $paths) {
    $file = Join-Path $build $rel
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
    Copy-Item -LiteralPath $file -Destination $bin
}
foreach ($name in @('Start-OCE.ps1','README.txt')) { Copy-Item (Join-Path $PSScriptRoot $name) $bin }
foreach ($name in @('LICENSE','THIRD_PARTY.md')) { Copy-Item (Join-Path $repo $name) $bin }
# Record exact project source and registry sources. No retail data or installed SDK is archived.
& git -C $repo archive --format=zip "--output=$source/project-source.zip" $sha
if ($LASTEXITCODE -ne 0) { throw 'Source archive failed' }
Push-Location (Join-Path $repo 'sources/mudcrab')
try {
    & cargo +1.98.1 vendor --locked --versioned-dirs (Join-Path $source 'cargo-vendor') | Set-Content -LiteralPath (Join-Path $source 'cargo-vendor-config.toml') -Encoding utf8
    if ($LASTEXITCODE -ne 0) { throw 'Cargo source vendoring failed' }
} finally { Pop-Location }
# Retain the actual vcpkg SQLite source and recipe; Windows workflow disables binary caching.
$vcpkg = $env:VCPKG_INSTALLATION_ROOT
if (!$vcpkg) { throw 'VCPKG_INSTALLATION_ROOT missing' }
$sqlsrc = Join-Path $vcpkg 'buildtrees/sqlite3/src'
if (!(Test-Path $sqlsrc -PathType Container)) { throw 'SQLite corresponding source unavailable' }
Copy-Item -Recurse -LiteralPath $sqlsrc -Destination (Join-Path $source 'sqlite-source')
Copy-Item -Recurse -LiteralPath (Join-Path $vcpkg 'ports/sqlite3') -Destination (Join-Path $source 'sqlite-port')
& (Join-Path $vcpkg 'vcpkg.exe') list | Set-Content -LiteralPath (Join-Path $source 'vcpkg-packages.txt')
if ($LASTEXITCODE -ne 0) { throw 'vcpkg list failed' }
& git -C $vcpkg rev-parse HEAD | Set-Content -LiteralPath (Join-Path $source 'vcpkg-commit.txt')
if ($LASTEXITCODE -ne 0) { throw 'vcpkg revision unavailable' }
& rustc +1.98.1 -Vv | Set-Content -LiteralPath (Join-Path $source 'rust-toolchain.txt')
if ($LASTEXITCODE -ne 0) { throw 'Rust toolchain unavailable' }
# Copy notices without flattening collisions. Upstream license files stay intact.
& python (Join-Path $repo 'packaging/windows/collect_notices.py') $repo (Join-Path $source 'cargo-vendor') (Join-Path $source 'sqlite-port') (Join-Path $bin 'notices')
if ($LASTEXITCODE -ne 0) { throw 'Notice collection failed' }
# Inspect PE import tables. Do not copy Windows SDK/system DLLs or debug CRT.
$vswhere = Join-Path "${env:ProgramFiles(x86)}" 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = (& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
if (!$vs) { throw 'MSVC installation not found' }
$dump = Get-ChildItem (Join-Path $vs 'VC/Tools/MSVC') -Directory | Sort-Object Name -Descending | ForEach-Object { Join-Path $_.FullName 'bin/Hostx64/x64/dumpbin.exe' } | Where-Object { Test-Path $_ } | Select-Object -First 1
if (!$dump) { throw 'dumpbin not found' }
$deps = Join-Path $bin 'dependencies.txt'
foreach ($file in (Get-ChildItem $bin -File | Where-Object Extension -in '.dll','.exe')) {
    $lines = @(& $dump /nologo /dependents $file.FullName)
    if ($LASTEXITCODE -ne 0) { throw "PE dependency inspection failed: $file" }
    $lines | Add-Content -LiteralPath $deps
    foreach ($line in $lines) {
        if ($line -notmatch '^\s+([A-Za-z0-9_.-]+\.dll)\s*$') { continue }
        $dll = $Matches[1]
        if ($dll -match '^(msvcp\d+d|msvcr\d+d|vcruntime\d+(?:_\d+)?d|ucrtbased|msvcrtd)\.dll$') { throw "Debug CRT imported: $dll" }
        if ($dll -match '^(api-ms-|ext-ms-)') { continue }
        if (!(Test-Path (Join-Path $bin $dll)) -and !(Test-Path (Join-Path $env:SystemRoot "System32/$dll"))) {
            throw "Unresolved runtime dependency $dll in $file"
        }
    }
}
@"
OpenCreationEngine 0.9.2
Commit: $sha
Source: https://github.com/roxas458/OpenCreationEngine/tree/$sha
Companion corresponding-source artifact: OpenCreationEngine-0.9.2-corresponding-source, same Actions run.
Build: CMake Windows x64 Release; pinned Cargo lock and Rust 1.98.1; SQLite release vcpkg x64-windows-static-md. Full manual validation workflow at .github/workflows/windows-validation.yml.
Microsoft Visual C++ Redistributable is a separate system prerequisite. No proprietary game data is provided.
"@ | Set-Content -LiteralPath (Join-Path $bin 'BUILD-SOURCE.txt')
Copy-Item (Join-Path $bin 'BUILD-SOURCE.txt') $source
# Exercise the exact staged package, not the binaries in the build tree.
& (Join-Path $bin 'Start-OCE.ps1') -Mode Probe
if (!$?) { throw 'Packaged ABI probe failed' }
$probe = Get-ChildItem (Join-Path $bin 'logs') -Recurse -Filter 'abi.log' | Select-Object -First 1
if (!$probe -or !(Select-String -LiteralPath $probe.FullName -Pattern 'Renderer ABI 2 exports OK' -Quiet)) { throw 'Packaged ABI probe evidence missing' }
Copy-Item $probe.FullName (Join-Path $bin 'package-probe.log')
Remove-Item -Recurse -LiteralPath (Join-Path $bin 'logs')
$manifest = Join-Path $bin 'SHA256SUMS.txt'
Get-ChildItem $bin -File -Recurse | Sort-Object FullName | ForEach-Object {
    $rel = [IO.Path]::GetRelativePath($bin,$_.FullName).Replace('\','/')
    "$((Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName).Hash.ToLowerInvariant())  $rel"
} | Set-Content -LiteralPath $manifest
Write-Host "Windows package staged: $bin"
