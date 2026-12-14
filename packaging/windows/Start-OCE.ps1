# SPDX-License-Identifier: GPL-3.0-or-later
[CmdletBinding()]
param(
    [ValidateSet('Convert','Play','Capture','Probe')][string]$Mode = 'Play',
    [string]$Data,
    [string]$Session,
    [string]$Plugins,
    [uint32]$World = 0,
    [Nullable[int]]$X,
    [Nullable[int]]$Y,
    [ValidateSet('low','balanced','high')][string]$Profile = 'low'
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$root = $PSScriptRoot
$runtime = Join-Path $root 'oce_runtime.exe'
$converter = Join-Path $root 'converter.exe'
$library = Join-Path $root 'engine.dll'
$renderer = Join-Path $root 'oce_renderer.exe'
foreach ($file in @($runtime,$converter,$library,$renderer)) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file. Extract the entire package." }
}
$logRoot = Join-Path $root 'logs'
New-Item -ItemType Directory -Force -Path $logRoot | Out-Null
$log = Join-Path $logRoot ((Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $log | Out-Null
function Invoke-Oce([string[]]$Arguments,[string]$Name) {
    Write-Host "OCE: $Name"
    & $runtime @Arguments 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath (Join-Path $log "$Name.log") | Out-Host
    $code = $LASTEXITCODE
    if ($code -ne 0) { throw "$Name failed with exit code $code. See $log" }
}
try {
    Invoke-Oce -Arguments @('--probe-renderer',$library) -Name 'abi'
    if ($Mode -eq 'Probe') { return }
    if (!$Session) { $Session = Read-Host 'Path to NEW conversion session (Convert) or existing session (Play/Capture)' }
    if ([string]::IsNullOrWhiteSpace($Session)) { throw 'Session is required' }
    $Session = [IO.Path]::GetFullPath($Session)
    if ($Mode -eq 'Convert') {
        if (!$Data) { $Data = Read-Host 'Path to your Skyrim Special Edition Data folder' }
        $Data = (Resolve-Path -LiteralPath $Data).Path
        if (!(Test-Path -LiteralPath (Join-Path $Data 'Skyrim.esm') -PathType Leaf)) { throw 'Skyrim.esm is missing' }
        $argsList = @('--convert-skyrim',$converter,$Data,$Session)
        if ($Plugins) { $argsList += (Resolve-Path -LiteralPath $Plugins).Path }
        Invoke-Oce -Arguments $argsList -Name 'conversion'
        Write-Host "Conversion completed. Run Play using this session: $Session"
        return
    }
    $pack = Join-Path $Session 'pack'
    if (!(Test-Path -LiteralPath (Join-Path $pack 'skyrim_world.db') -PathType Leaf)) { throw 'Convert the original Data first' }
    $worlds = @(& $runtime --worldspaces $pack)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot list worldspaces' }
    $worlds | Set-Content -LiteralPath (Join-Path $log 'worldspaces.txt')
    if ($World -eq 0) {
        $tamriel = @($worlds | Where-Object { $_ -match '^\d+\s+Tamriel\s*$' })
        if ($tamriel.Count -ne 1) { throw 'Tamriel not uniquely found. Check worldspaces.txt and specify -World (decimal).' }
        $World = [uint32]($tamriel[0] -split '\s+')[0]
    }
    if (($null -eq $X) -ne ($null -eq $Y)) { throw 'Specify both X and Y or neither' }
    if ($null -eq $X) {
        $grids = @(& $runtime --land-cells $pack "$World")
        if ($LASTEXITCODE -ne 0 -or $grids.Count -eq 0) { throw 'No LAND cell found' }
        $grids | Set-Content -LiteralPath (Join-Path $log 'cells.txt')
        foreach ($candidate in $grids) {
            if ($candidate -notmatch '^(-?\d+)\s+(-?\d+)
    "World=$World X=$X Y=$Y Profile=$Profile Mode=$Mode" | Set-Content -LiteralPath (Join-Path $log 'session.txt')
    if ($Mode -eq 'Capture') {
        Invoke-Oce -Arguments @('--capture-skyrim',$renderer,$converter,$pack,"$World","$X","$Y",$Profile,(Join-Path $log 'capture')) -Name 'capture'
    } else {
        Invoke-Oce -Arguments @('--play-skyrim',$library,$converter,$pack,"$World","$X","$Y",$Profile) -Name 'runtime'
    }
} catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $log 'error.txt')
    throw
} finally {
    Write-Host "Diagnostics: $log"
}
) { continue }
            $cx = [int]$Matches[1]; $cy = [int]$Matches[2]
            try {
                Invoke-Oce -Arguments @('--cell-header',$pack,"$World","$cx","$cy") -Name "cell-$cx-$cy"
                $X = $cx; $Y = $cy
                break
            } catch {
                Write-Warning "LAND candidate ($cx,$cy) failed validation; trying another candidate."
            }
        }
        if ($null -eq $X) { throw 'No readable LAND candidate. Inspect the cell logs.' }
    } else {
        Invoke-Oce -Arguments @('--cell-header',$pack,"$World","$X","$Y") -Name 'cell'
    }
    "World=$World X=$X Y=$Y Profile=$Profile Mode=$Mode" | Set-Content -LiteralPath (Join-Path $log 'session.txt')
    if ($Mode -eq 'Capture') {
        Invoke-Oce -Arguments @('--capture-skyrim',$renderer,$converter,$pack,"$World","$X","$Y",$Profile,(Join-Path $log 'capture')) -Name 'capture'
    } else {
        Invoke-Oce -Arguments @('--play-skyrim',$library,$converter,$pack,"$World","$X","$Y",$Profile) -Name 'runtime'
    }
} catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $log 'error.txt')
    throw
} finally {
    Write-Host "Diagnostics: $log"
}
