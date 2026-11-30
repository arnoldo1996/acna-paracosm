param(
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$juce = Join-Path $root "external\JUCE"

if (-not (Test-Path (Join-Path $juce "CMakeLists.txt"))) {
    Write-Host "JUCE not found. Cloning JUCE 8.0.9..."
    New-Item -ItemType Directory -Force -Path (Join-Path $root "external") | Out-Null
    git clone --depth 1 --branch 8.0.9 https://github.com/juce-framework/JUCE.git $juce
}

cmake -S $root -B (Join-Path $root "build") -G "Visual Studio 17 2022" -A x64

cmake --build (Join-Path $root "build") --config $Configuration --target ParacosmTests --parallel 8
cmake --build (Join-Path $root "build") --config $Configuration --target ACNA_PARACOSM_VST3 ACNA_PARACOSM_Standalone --parallel 8
cmake --build (Join-Path $root "build") --config $Configuration --target ParacosmPluginLoadTest --parallel 8

Write-Host ""
Write-Host "Build complete:"
Write-Host "  VST3:       build\ACNA_PARACOSM_artefacts\$Configuration\VST3\ACNA PARACOSM.vst3"
Write-Host "  Standalone: build\ACNA_PARACOSM_artefacts\$Configuration\Standalone\ACNA PARACOSM.exe"
Write-Host "  Tests:      build\ParacosmTests_artefacts\$Configuration\ParacosmTests.exe"
Write-Host "  Host check: build\ParacosmPluginLoadTest_artefacts\$Configuration\ParacosmPluginLoadTest.exe"
