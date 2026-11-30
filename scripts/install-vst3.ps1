param(
    [string]$Configuration = "Release",
    [string]$Destination = "C:\Program Files\Common Files\VST3"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root "build\ACNA_PARACOSM_artefacts\$Configuration\VST3\ACNA PARACOSM.vst3"

if (-not (Test-Path $source)) {
    throw "VST3 not built. Run scripts\build.ps1 first."
}

$target = Join-Path $Destination "ACNA PARACOSM.vst3"
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
if (Test-Path $target) {
    Remove-Item -Path $target -Recurse -Force
}
Copy-Item -Path $source -Destination $target -Recurse -Force

Write-Host "Installed: $target"
