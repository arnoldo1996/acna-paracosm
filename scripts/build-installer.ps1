param(
    [string]$Configuration = "Release",
    [string]$Version = "0.1.0",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build\ACNA_PARACOSM_artefacts\$Configuration"
$dist = Join-Path $root "dist"

$vst3 = Join-Path $build "VST3\ACNA PARACOSM.vst3"
$standalone = Join-Path $build "Standalone\ACNA PARACOSM.exe"

if (-not $SkipBuild) {
    cmake --build (Join-Path $root "build") --config $Configuration `
        --target ACNA_PARACOSM_VST3 ACNA_PARACOSM_Standalone --parallel 8
}

if (-not (Test-Path $vst3)) { throw "VST3 build not found at $vst3" }
if (-not (Test-Path $standalone)) { throw "Standalone build not found at $standalone" }

New-Item -ItemType Directory -Force -Path $dist | Out-Null

# --- Inno Setup installer -------------------------------------------------
$isccCandidates = @(
    "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
    "$env:ProgramFiles(x86)\Inno Setup 6\ISCC.exe",
    "$env:ProgramFiles\Inno Setup 6\ISCC.exe"
)
$iscc = $isccCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $iscc) {
    throw "Inno Setup 6 (ISCC.exe) was not found. Install it with: winget install --id JRSoftware.InnoSetup"
}

$iss = Join-Path $root "installer\ACNA_PARACOSM.iss"
& $iscc $iss
if ($LASTEXITCODE -ne 0) { throw "Inno Setup compilation failed." }

# --- Portable zip ---------------------------------------------------------
$portable = Join-Path $build "portable"
if (Test-Path $portable) { Remove-Item $portable -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $portable "VST3") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $portable "Standalone") | Out-Null

Copy-Item $vst3 (Join-Path $portable "VST3\ACNA PARACOSM.vst3") -Recurse -Force
Copy-Item $standalone (Join-Path $portable "Standalone\ACNA PARACOSM.exe") -Force
Copy-Item (Join-Path $root "installer\INSTALL.txt") (Join-Path $portable "INSTALL.txt") -Force
Copy-Item (Join-Path $root "README.md") (Join-Path $portable "README.md") -Force
New-Item -ItemType Directory -Force -Path (Join-Path $portable "docs") | Out-Null
Copy-Item (Join-Path $root "docs\UI_Gallery.md") (Join-Path $portable "docs\UI_Gallery.md") -Force
Copy-Item (Join-Path $root "docs\Palette.md") (Join-Path $portable "docs\Palette.md") -Force

$zip = Join-Path $dist "ACNA_PARACOSM_v${Version}_Portable.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $portable "*") -DestinationPath $zip -CompressionLevel Optimal

Write-Host ""
Write-Host "Installer build complete:"
Get-ChildItem $dist -File | Select-Object Name, Length, LastWriteTime | Format-Table -AutoSize
