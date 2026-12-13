<#
.SYNOPSIS
    Publishes docs/wiki/*.md to the GitHub Wiki repository (SkyrimTrueBloodDovahkiin.wiki.git).
.DESCRIPTION
    Clones the GitHub Wiki repo into a temporary folder using Windows native git/Schannel
    credentials, mirrors all Markdown pages from docs/wiki/, commits changes if present,
    and pushes to the wiki remote's default branch.
#>
[CmdletBinding()]
param(
    [string]$RepoUrl = "https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin.wiki.git",
    [string]$WikiSourceDir = ""
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($WikiSourceDir)) {
    $scriptDir = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
    $WikiSourceDir = Join-Path $scriptDir "..\docs\wiki"
}

$resolvedSource = (Resolve-Path $WikiSourceDir).Path
$wikiFiles = Get-ChildItem -Path $resolvedSource -Filter "*.md" -File
if (-not $wikiFiles -or $wikiFiles.Count -eq 0) {
    throw "No Markdown files found in $resolvedSource"
}

$tempDir = Join-Path ([System.IO.Path]::GetTempPath()) ("tbd_wiki_publish_" + [Guid]::NewGuid().ToString("N"))

try {
    Write-Host "[Wiki] Checking remote repository: $RepoUrl"
    $null = & git ls-remote $RepoUrl 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "GitHub Wiki remote is not initialized yet. Open https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/wiki once in your browser, click 'Create the first page' and Save, then re-run scripts\Publish-GitHubWiki.ps1."
        exit 2
    }

    Write-Host "[Wiki] Cloning wiki remote into temporary workspace..."
    & git clone $RepoUrl $tempDir
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to clone $RepoUrl"
    }

    # Remove stale markdown pages in the cloned wiki before copying fresh pages
    Get-ChildItem -Path $tempDir -Filter "*.md" -File | Remove-Item -Force

    foreach ($file in $wikiFiles) {
        Copy-Item -Path $file.FullName -Destination (Join-Path $tempDir $file.Name) -Force
    }

    Push-Location $tempDir
    try {
        & git add -A
        $status = & git status --porcelain
        if (-not $status) {
            Write-Host "[Wiki] Wiki is already up to date ($($wikiFiles.Count) pages)."
            exit 0
        }

        & git commit -m "Publish True Blood Dovahkiin GitHub Wiki ($($wikiFiles.Count) pages)"
        if ($LASTEXITCODE -ne 0) {
            throw "git commit failed."
        }

        $branch = (& git rev-parse --abbrev-ref HEAD).Trim()
        & git push origin $branch
        if ($LASTEXITCODE -ne 0) {
            throw "git push failed."
        }

        Write-Host "[Wiki] Successfully published $($wikiFiles.Count) pages to $RepoUrl ($branch)."
    }
    finally {
        Pop-Location
    }
}
finally {
    if (Test-Path $tempDir) {
        Remove-Item -Path $tempDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}
