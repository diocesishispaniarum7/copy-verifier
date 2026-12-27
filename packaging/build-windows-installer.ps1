# Generates the Windows installer from the deployed dist\ folder.
#
# Usage on Windows 11:
#   powershell -ExecutionPolicy Bypass -File packaging\build-windows-installer.ps1
#
# Requires NSIS (winget install -e --id NSIS.NSIS).

[CmdletBinding()]
param(
    [string]$Version,
    [string]$SourceDir,
    [string]$Makensis
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot

if (-not $Version) {
    $cmake = Get-Content -LiteralPath (Join-Path $Root "CMakeLists.txt") -Raw
    $match = [regex]::Match($cmake, 'VERSION\s+([0-9]+(?:\.[0-9]+){1,3})')
    if (-not $match.Success) { throw "Could not read version from CMakeLists.txt." }
    $Version = $match.Groups[1].Value
}

if (-not $SourceDir) {
    $SourceDir = Join-Path $Root "dist\copy-verifier-$Version-win64"
}
if (-not (Test-Path -LiteralPath (Join-Path $SourceDir "copy-verifier.exe"))) {
    throw "Deployed folder not found: $SourceDir"
}

if (-not $Makensis) {
    $cmd = Get-Command "makensis.exe" -ErrorAction SilentlyContinue
    if ($cmd) { $Makensis = $cmd.Source }
    else {
        foreach ($candidate in @("$env:ProgramFiles\NSIS\makensis.exe", "${env:ProgramFiles(x86)}\NSIS\makensis.exe")) {
            if (Test-Path -LiteralPath $candidate) { $Makensis = $candidate; break }
        }
    }
}
if (-not $Makensis) {
    throw "NSIS not found. Install it with: winget install -e --id NSIS.NSIS"
}

Write-Host "==> Generating installer for version $Version" -ForegroundColor Cyan
& $Makensis "/DAPP_VERSION=$Version" "/DSOURCE_DIR=$SourceDir" (Join-Path $Root "installer\copy-verifier.nsi")
if ($LASTEXITCODE -ne 0) { throw "NSIS failed to build the installer." }

$setup = Join-Path $Root "dist\copy-verifier-$Version-win64-setup.exe"
Get-Item -LiteralPath $setup | Format-List FullName, Length, LastWriteTime
