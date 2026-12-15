param(
    [string]$Version = "1.3.0",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
Push-Location $repoRoot
try {
    if (-not $SkipBuild) {
        Write-Host "[Package] Generating TrueBloodDovahkiin.esl..." -ForegroundColor Cyan
        python "$repoRoot\scripts\Build-TrueBloodEsl.py"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

        Write-Host "[Package] Building windows-release & running CTest..." -ForegroundColor Cyan
        & "$repoRoot\scripts\Build-Project.ps1" -Preset release
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    $required = @(
        "skyrim\Data\TrueBloodDovahkiin.esl",
        "skyrim\Data\SEQ\TrueBloodDovahkiin.seq",
        "skyrim\Data\SKSE\Plugins\TrueBloodDovahkiin.dll",
        "skyrim\Data\SKSE\Plugins\TrueBloodDovahkiin.ini",
        "skyrim\Data\SKSE\Plugins\TrueBloodDovahkiin\DragonbornProfile.json",
        "skyrim\Data\SKSE\Plugins\TrueBloodDovahkiin\CampaignGraph.json",
        "fomod\info.xml",
        "fomod\ModuleConfig.xml"
    )
    foreach ($rel in $required) {
        $full = Join-Path $repoRoot $rel
        if (-not (Test-Path $full) -or (Get-Item $full).Length -eq 0) {
            throw "Required release artifact missing or empty: $full"
        }
    }

    $distDir = Join-Path $repoRoot "dist"
    $stagingDir = Join-Path $distDir "staging"
    if (Test-Path $stagingDir) {
        Remove-Item $stagingDir -Recurse -Force
    }
    New-Item -ItemType Directory -Path $stagingDir -Force | Out-Null

    Copy-Item (Join-Path $repoRoot "skyrim\Data") (Join-Path $stagingDir "Data") -Recurse -Force
    Copy-Item (Join-Path $repoRoot "fomod") (Join-Path $stagingDir "fomod") -Recurse -Force
    Copy-Item (Join-Path $repoRoot "README.md") (Join-Path $stagingDir "README.md") -Force
    Copy-Item (Join-Path $repoRoot "CHANGELOG.md") (Join-Path $stagingDir "CHANGELOG.md") -Force
    if (Test-Path (Join-Path $repoRoot "LICENSE")) {
        Copy-Item (Join-Path $repoRoot "LICENSE") (Join-Path $stagingDir "LICENSE") -Force
    }

    $archiveName = "TrueBloodDovahkiin-v$Version-SE-AE-VR.zip"
    $archivePath = Join-Path $distDir $archiveName
    if (Test-Path $archivePath) {
        Remove-Item $archivePath -Force
    }
    Compress-Archive -Path "$stagingDir\*" -DestinationPath $archivePath -CompressionLevel Optimal

    $checksumFile = Join-Path $distDir "SHA256SUMS.txt"
    $hash = (Get-FileHash $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
    $dllHash = (Get-FileHash (Join-Path $repoRoot "skyrim\Data\SKSE\Plugins\TrueBloodDovahkiin.dll") -Algorithm SHA256).Hash.ToLowerInvariant()
    $eslHash = (Get-FileHash (Join-Path $repoRoot "skyrim\Data\TrueBloodDovahkiin.esl") -Algorithm SHA256).Hash.ToLowerInvariant()

    @(
        "$hash  $archiveName"
        "$dllHash  Data/SKSE/Plugins/TrueBloodDovahkiin.dll"
        "$eslHash  Data/TrueBloodDovahkiin.esl"
    ) | Set-Content -Path $checksumFile -Encoding UTF8

    $zipSize = (Get-Item $archivePath).Length
    Write-Host "[Package] Created $archivePath ($zipSize bytes)" -ForegroundColor Green
    Write-Host "[Package] SHA256: $hash" -ForegroundColor Green
}
finally {
    Pop-Location
}
