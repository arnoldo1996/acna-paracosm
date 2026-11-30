param(
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

cmake --build (Join-Path $root "build") --config $Configuration --target ParacosmTests --parallel 8
& (Join-Path $root "build\ParacosmTests_artefacts\$Configuration\ParacosmTests.exe")
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$loadTest = Join-Path $root "build\ParacosmPluginLoadTest_artefacts\$Configuration\ParacosmPluginLoadTest.exe"
if (Test-Path $loadTest) {
    cmake --build (Join-Path $root "build") --config $Configuration --target ParacosmPluginLoadTest --parallel 8
    & $loadTest
    exit $LASTEXITCODE
}

exit 0
