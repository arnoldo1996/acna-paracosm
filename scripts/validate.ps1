param(
    [string]$PluginPath = "",
    [int]$Strictness = 5,
    [switch]$SkipGuiTests
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PluginPath)) {
    $PluginPath = Join-Path $root "build\ACNA_PARACOSM_artefacts\Release\VST3\ACNA PARACOSM.vst3"
}

if (-not (Test-Path $PluginPath)) {
    throw "Plugin not found at $PluginPath. Run scripts\build.ps1 first."
}

$tools = Join-Path $root "build\tools\pluginval"
$exe = Join-Path $tools "pluginval.exe"
if (-not (Test-Path $exe)) {
    New-Item -ItemType Directory -Force -Path $tools | Out-Null
    $zip = Join-Path $tools "pluginval.zip"
    if (-not (Test-Path $zip)) {
        Invoke-WebRequest -Uri "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_Windows.zip" -OutFile $zip
    }
    Expand-Archive -Path $zip -DestinationPath $tools -Force
}

$outDir = Join-Path $root "build\pluginval"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$arguments = @("--strictness-level", "$Strictness", "--validate", $PluginPath, "--output-dir", $outDir)
if ($SkipGuiTests) { $arguments += "--skip-gui-tests" }

& $exe @arguments
exit $LASTEXITCODE
