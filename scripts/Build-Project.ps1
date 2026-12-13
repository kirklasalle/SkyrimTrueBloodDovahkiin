param(
    [ValidateSet("standalone", "release", "debug")]
    [string]$Preset = "release"
)

$ErrorActionPreference = "Stop"

$configurePreset = switch ($Preset) {
    "standalone" { "standalone" }
    "debug"      { "windows-debug" }
    default      { "windows-release" }
}

Write-Host "[TrueBloodDovahkiin] Configuring ($configurePreset)..." -ForegroundColor Cyan
cmake --preset $configurePreset
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "[TrueBloodDovahkiin] Building ($Preset)..." -ForegroundColor Cyan
cmake --build --preset $Preset
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "[TrueBloodDovahkiin] Running CTest ($Preset)..." -ForegroundColor Cyan
ctest --preset $Preset --output-on-failure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "[TrueBloodDovahkiin] All builds and tests passed!" -ForegroundColor Green
