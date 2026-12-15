[CmdletBinding()]
param(
    [ValidateSet("menu", "play", "install", "uninstall", "preflight", "backup", "rebuild", "logs")]
    [string]$Action = "menu",
    [string]$SkyrimDir = "",
    [switch]$Force
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$StagedDataRoot = Join-Path $RepoRoot "skyrim\Data"
$SavesDir = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "My Games\Skyrim Special Edition\Saves"
$SkseLogPath = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log"
$PluginsTxtPath = Join-Path $env:LOCALAPPDATA "Skyrim Special Edition\plugins.txt"
$BackupRoot = Join-Path $RepoRoot "backups"
$ManagerLogPath = Join-Path $RepoRoot "logs\TrueBloodManager.log"
$Version = "1.3.0"

function Write-TraceLog {
    param(
        [string]$Message,
        [ValidateSet("INFO", "WARN", "ERROR")]
        [string]$Level = "INFO"
    )
    $logDir = Split-Path -Parent $ManagerLogPath
    if (-not (Test-Path $logDir)) {
        New-Item -ItemType Directory -Path $logDir -Force | Out-Null
    }
    $stamp = Get-Date -Format "yyyy-MM-dd HH:mm:ss.fff"
    Add-Content -Path $ManagerLogPath -Value "[$stamp] [$Level] $Message" -Encoding UTF8
}

function Resolve-SkyrimPath {
    param([string]$Explicit)
    if ($Explicit -and ((Test-Path (Join-Path $Explicit "SkyrimSE.exe")) -or (Test-Path (Join-Path $Explicit "SkyrimVR.exe")))) {
        return (Resolve-Path $Explicit).Path
    }
    $candidates = @(
        "C:\Program Files (x86)\Steam\steamapps\common\Skyrim Special Edition",
        "C:\Program Files (x86)\Steam\steamapps\common\SkyrimVR",
        "D:\SteamLibrary\steamapps\common\Skyrim Special Edition",
        "D:\SteamLibrary\steamapps\common\SkyrimVR"
    )
    try {
        foreach ($regPath in @(
            "HKLM:\SOFTWARE\WOW6432Node\Bethesda Softworks\Skyrim Special Edition",
            "HKLM:\SOFTWARE\WOW6432Node\Bethesda Softworks\Skyrim VR"
        )) {
            $reg = Get-ItemProperty -Path $regPath -ErrorAction SilentlyContinue
            if ($reg -and $reg.'Installed Path') {
                $candidates = @($reg.'Installed Path') + $candidates
            }
        }
    } catch {}
    foreach ($c in $candidates) {
        if ($c -and ((Test-Path (Join-Path $c "SkyrimSE.exe")) -or (Test-Path (Join-Path $c "SkyrimVR.exe")))) {
            return (Resolve-Path $c).Path
        }
    }
    return "C:\Program Files (x86)\Steam\steamapps\common\Skyrim Special Edition"
}

function Get-Sha256Hex {
    param([string]$FilePath)
    return (Get-FileHash -Path $FilePath -Algorithm SHA256).Hash.ToLowerInvariant()
}

function Get-StagedPayloadFiles {
    $list = New-Object System.Collections.Generic.List[string]
    $fixed = @(
        "TrueBloodDovahkiin.esl",
        "SEQ\TrueBloodDovahkiin.seq",
        "SKSE\Plugins\TrueBloodDovahkiin.dll",
        "SKSE\Plugins\TrueBloodDovahkiin.ini",
        "SKSE\Plugins\TrueBloodDovahkiin\DragonbornProfile.json",
        "SKSE\Plugins\TrueBloodDovahkiin\CampaignGraph.json"
    )
    foreach ($rel in $fixed) {
        $list.Add($rel)
    }
    $voiceRoot = Join-Path $StagedDataRoot "Sound\Voice\TrueBloodDovahkiin.esl"
    if (Test-Path $voiceRoot) {
        Get-ChildItem -Path $voiceRoot -Recurse -Filter "*.wav" | Sort-Object FullName | ForEach-Object {
            $rel = $_.FullName.Substring($StagedDataRoot.Length).TrimStart('\', '/')
            $list.Add($rel)
        }
    }
    return $list
}

function Get-PreflightReport {
    param([string]$TargetSkyrim)

    $report = [ordered]@{
        SkyrimDir            = $TargetSkyrim
        SkyrimExists         = Test-Path (Join-Path $TargetSkyrim "SkyrimSE.exe")
        SkyrimVersion        = "Missing"
        SkseLoaderExists     = Test-Path (Join-Path $TargetSkyrim "skse64_loader.exe")
        SkseRuntimeDlls      = @()
        SkseParityOk         = $false
        AddressLibFiles      = @()
        AddressLibParityOk   = $false
        SkyrimRunning        = $null -ne (Get-Process -Name "SkyrimSE" -ErrorAction SilentlyContinue)
        PluginsTxtExists     = Test-Path $PluginsTxtPath
        EslActiveInPlugins   = $false
        SavesCount           = 0
        CoSavesCount         = 0
        StagedComplete       = $true
        MissingStaged        = @()
        InstalledManifest    = $false
        InstalledFilesOk     = $false
        InstalledDllPresent  = Test-Path (Join-Path $TargetSkyrim "Data\SKSE\Plugins\TrueBloodDovahkiin.dll")
        InstalledEslPresent  = Test-Path (Join-Path $TargetSkyrim "Data\TrueBloodDovahkiin.esl")
    }

    if ($report.SkyrimExists) {
        $report.SkyrimVersion = (Get-Item (Join-Path $TargetSkyrim "SkyrimSE.exe")).VersionInfo.ProductVersion
        $verParts = $report.SkyrimVersion.Split('.')
        $verTag = if ($verParts.Length -ge 3) { "$($verParts[0])_$($verParts[1])_$($verParts[2])" } else { "" }
        $verDash = if ($verParts.Length -ge 3) { "$($verParts[0])-$($verParts[1])-$($verParts[2])" } else { "" }

        $skseDlls = Get-ChildItem -Path $TargetSkyrim -Filter "skse64_*.dll" -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -ne "skse64_steam_loader.dll" } |
            Select-Object -ExpandProperty Name
        $report.SkseRuntimeDlls = @($skseDlls)
        if ($verTag -and ($report.SkseRuntimeDlls -contains "skse64_$verTag.dll")) {
            $report.SkseParityOk = $true
        }

        $pluginsFolder = Join-Path $TargetSkyrim "Data\SKSE\Plugins"
        $addrBins = Get-ChildItem -Path $pluginsFolder -Filter "versionlib-*.bin" -ErrorAction SilentlyContinue |
            Select-Object -ExpandProperty Name
        $report.AddressLibFiles = @($addrBins)
        if ($verDash -and (($report.AddressLibFiles | Where-Object { $_ -like "versionlib-$verDash*" }).Count -gt 0)) {
            $report.AddressLibParityOk = $true
        }
    }

    if ($report.PluginsTxtExists) {
        $lines = Get-Content -Path $PluginsTxtPath -ErrorAction SilentlyContinue
        foreach ($ln in $lines) {
            $t = $ln.Trim()
            if ($t -ieq "*TrueBloodDovahkiin.esl") {
                $report.EslActiveInPlugins = $true
                break
            }
        }
    }

    if (Test-Path $SavesDir) {
        $report.SavesCount = (Get-ChildItem -Path $SavesDir -Filter "*.ess" -ErrorAction SilentlyContinue | Measure-Object).Count
        $report.CoSavesCount = (Get-ChildItem -Path $SavesDir -Filter "*.skse" -ErrorAction SilentlyContinue | Measure-Object).Count
    }

    foreach ($rel in (Get-StagedPayloadFiles)) {
        $src = Join-Path $StagedDataRoot $rel
        if (-not (Test-Path $src) -or (Get-Item $src).Length -eq 0) {
            $report.StagedComplete = $false
            $report.MissingStaged += $rel
        }
    }

    $manifestPath = Join-Path $TargetSkyrim "Data\SKSE\Plugins\TrueBloodDovahkiin\install_manifest.json"
    if (Test-Path $manifestPath) {
        $report.InstalledManifest = $true
        try {
            $manifest = Get-Content -Path $manifestPath -Raw | ConvertFrom-Json
            $allMatch = $true
            foreach ($entry in $manifest.files) {
                $dst = Join-Path $TargetSkyrim ("Data\" + $entry.relativePath)
                if (-not (Test-Path $dst) -or ((Get-Sha256Hex $dst) -ne $entry.sha256)) {
                    $allMatch = $false
                    break
                }
            }
            $report.InstalledFilesOk = $allMatch
        } catch {
            $report.InstalledFilesOk = $false
        }
    }

    return [PSCustomObject]$report
}

function Show-PreflightReport {
    param([Parameter(Mandatory)]$Report)

    Write-Host ""
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host " True Blood Dovahkiin v$Version - Preflight & Health Check" -ForegroundColor Cyan
    Write-Host "============================================================" -ForegroundColor Cyan

    $mark = {
        param([bool]$Ok, [string]$Label, [string]$Detail)
        $tag = if ($Ok) { "[PASS]" } else { "[FAIL]" }
        $color = if ($Ok) { "Green" } else { "Red" }
        Write-Host ("  {0} {1,-28} : {2}" -f $tag, $Label, $Detail) -ForegroundColor $color
    }

    & $mark $Report.SkyrimExists "Skyrim Special Edition" "$($Report.SkyrimDir) (v$($Report.SkyrimVersion))"
    & $mark ($Report.SkseLoaderExists -and $Report.SkseParityOk) "SKSE64 Loader & Parity" ("Loader=$($Report.SkseLoaderExists) | DLLs=" + ($Report.SkseRuntimeDlls -join ", "))
    & $mark $Report.AddressLibParityOk "Address Library" ($Report.AddressLibFiles -join ", ")
    & $mark (-not $Report.SkyrimRunning) "Process Lock Check" ($(if ($Report.SkyrimRunning) { "SkyrimSE.exe IS RUNNING (close game before install/uninstall)" } else { "SkyrimSE.exe is closed" }))
    & $mark $Report.StagedComplete "Staged Repo Payload" ($(if ($Report.StagedComplete) { "All DLL, ESL, SEQ, INI, JSON & WAV files verified" } else { "Missing: $($Report.MissingStaged -join ', ')" }))
    & $mark $Report.PluginsTxtExists "Load Order (plugins.txt)" "$PluginsTxtPath (ESL Active=$($Report.EslActiveInPlugins))"
    Write-Host ("  [INFO] {0,-28} : {1} .ess saves, {2} .skse co-saves" -f "Skyrim Saves Folder", $Report.SavesCount, $Report.CoSavesCount) -ForegroundColor Gray

    if ($Report.InstalledManifest -and $Report.InstalledFilesOk -and $Report.EslActiveInPlugins) {
        Write-Host "  [STAT] Install Status               : INSTALLED & SHA-256 VERIFIED (v$Version ready)" -ForegroundColor Green
    }
    elseif ($Report.InstalledDllPresent -or $Report.InstalledEslPresent) {
        Write-Host "  [STAT] Install Status               : PARTIAL / UNVERIFIED (run Clean Install to sync)" -ForegroundColor Yellow
    }
    else {
        Write-Host "  [STAT] Install Status               : NOT INSTALLED (clean Vanilla/existing setup)" -ForegroundColor Yellow
    }
    Write-Host ""
}

function Invoke-BackupState {
    param([string]$Tag, [string]$TargetSkyrim)
    $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
    $dest = Join-Path $BackupRoot "$Tag-$stamp"
    New-Item -ItemType Directory -Path $dest -Force | Out-Null

    if (Test-Path $PluginsTxtPath) {
        Copy-Item -Path $PluginsTxtPath -Destination (Join-Path $dest "plugins.txt") -Force
    }
    $existingIni = Join-Path $TargetSkyrim "Data\SKSE\Plugins\TrueBloodDovahkiin.ini"
    if (Test-Path $existingIni) {
        Copy-Item -Path $existingIni -Destination (Join-Path $dest "TrueBloodDovahkiin.ini") -Force
    }
    $existingAppearance = Join-Path $TargetSkyrim "Data\SKSE\Plugins\TrueBloodDovahkiin\DragonbornAppearance.json"
    if (Test-Path $existingAppearance) {
        Copy-Item -Path $existingAppearance -Destination (Join-Path $dest "DragonbornAppearance.json") -Force
    }
    $saveCount = 0
    if (Test-Path $SavesDir) {
        $saveDest = Join-Path $dest "Saves"
        New-Item -ItemType Directory -Path $saveDest -Force | Out-Null
        Get-ChildItem -Path $SavesDir -File | ForEach-Object {
            Copy-Item -Path $_.FullName -Destination (Join-Path $saveDest $_.Name) -Force
            $saveCount++
        }
    }
    Write-TraceLog "Backed up plugins.txt + $saveCount save files -> $dest"
    Write-Host "  [BACKUP] Saved plugins.txt + $saveCount save files -> $dest" -ForegroundColor DarkCyan
    return $dest
}

function Show-RecentTraceLogs {
    Write-Host ""
    Write-Host "=== TrueBloodManager.log (last 25 lines) ===" -ForegroundColor Cyan
    if (Test-Path $ManagerLogPath) {
        Get-Content -Path $ManagerLogPath -Tail 25
    } else {
        Write-Host "  (No manager log yet at $ManagerLogPath)" -ForegroundColor Gray
    }
    Write-Host ""
    Write-Host "=== Skyrim SKSE TrueBloodDovahkiin.log (last 35 lines) ===" -ForegroundColor Cyan
    if (Test-Path $SkseLogPath) {
        Get-Content -Path $SkseLogPath -Tail 35
    } else {
        Write-Host "  (No Skyrim SKSE log yet at $SkseLogPath)" -ForegroundColor Gray
    }
    Write-Host ""
}

function Set-PluginsTxtEslState {
    param([bool]$Enable)
    $parent = Split-Path -Parent $PluginsTxtPath
    if (-not (Test-Path $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    $lines = @()
    if (Test-Path $PluginsTxtPath) {
        $lines = @(Get-Content -Path $PluginsTxtPath)
    }
    else {
        $lines = @(
            "# This file is used by Skyrim to keep track of your downloaded content.",
            "# Please do not modify this file."
        )
    }

    $filtered = New-Object System.Collections.Generic.List[string]
    foreach ($ln in $lines) {
        $t = $ln.Trim()
        if ($t -ieq "*TrueBloodDovahkiin.esl" -or $t -ieq "TrueBloodDovahkiin.esl") {
            continue
        }
        $filtered.Add($ln)
    }
    if ($Enable) {
        $filtered.Add("*TrueBloodDovahkiin.esl")
    }

    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllLines($PluginsTxtPath, $filtered.ToArray(), $utf8NoBom)
}

function Test-AllowedOwnedRelPath {
    param([string]$RelativePath)
    if ([string]::IsNullOrWhiteSpace($RelativePath)) { return $false }
    $norm = $RelativePath.Replace('/', '\').TrimStart('\')
    if ($norm.Contains('..') -or [System.IO.Path]::IsPathRooted($norm)) { return $false }

    $exactAllowed = @(
        "TrueBloodDovahkiin.esl",
        "SEQ\TrueBloodDovahkiin.seq",
        "SKSE\Plugins\TrueBloodDovahkiin.dll",
        "SKSE\Plugins\TrueBloodDovahkiin.ini"
    )
    foreach ($ex in $exactAllowed) {
        if ($norm -ieq $ex) { return $true }
    }
    if ($norm.StartsWith("SKSE\Plugins\TrueBloodDovahkiin\", [StringComparison]::OrdinalIgnoreCase)) { return $true }
    if ($norm.StartsWith("Sound\Voice\TrueBloodDovahkiin.esl\", [StringComparison]::OrdinalIgnoreCase)) { return $true }
    return $false
}

function Test-IsReparsePoint {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return $false }
    $item = Get-Item -LiteralPath $Path -Force -ErrorAction SilentlyContinue
    if (-not $item) { return $false }
    return (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0)
}

function Remove-TrackedInstallFiles {
    param([string]$TargetSkyrim)
    $dataDir = Join-Path $TargetSkyrim "Data"
    $canonDataDir = [System.IO.Path]::GetFullPath($dataDir).TrimEnd('\', '/') + "\"
    $manifestPath = Join-Path $dataDir "SKSE\Plugins\TrueBloodDovahkiin\install_manifest.json"

    $relPaths = New-Object System.Collections.Generic.HashSet[string]([StringComparer]::OrdinalIgnoreCase)
    if (Test-Path $manifestPath) {
        try {
            $manifest = Get-Content -Path $manifestPath -Raw | ConvertFrom-Json
            foreach ($entry in $manifest.files) {
                [void]$relPaths.Add($entry.relativePath)
            }
        } catch {}
    }
    foreach ($rel in (Get-StagedPayloadFiles)) {
        [void]$relPaths.Add($rel)
    }

    $removed = 0
    foreach ($rel in $relPaths) {
        if ([string]::IsNullOrWhiteSpace($rel)) { continue }
        if (-not (Test-AllowedOwnedRelPath -RelativePath $rel)) {
            Write-TraceLog "Blocked non-owned manifest path during uninstall: $rel" "WARN"
            Write-Warning "Skipping non-TrueBlood manifest path: $rel"
            continue
        }
        $full = Join-Path $dataDir $rel
        $canonFull = [System.IO.Path]::GetFullPath($full)
        if (-not $canonFull.StartsWith($canonDataDir, [StringComparison]::OrdinalIgnoreCase)) {
            Write-TraceLog "Blocked out-of-bounds manifest path during uninstall: $rel" "WARN"
            Write-Warning "Skipping unsafe manifest path outside Data\: $rel"
            continue
        }
        if (Test-IsReparsePoint -Path $canonFull) {
            Write-TraceLog "Blocked reparse point during uninstall: $canonFull" "WARN"
            Write-Warning "Skipping reparse point / junction: $canonFull"
            continue
        }
        if (Test-Path -LiteralPath $canonFull) {
            Remove-Item -LiteralPath $canonFull -Force
            $removed++
        }
    }
    if ((Test-Path -LiteralPath $manifestPath) -and -not (Test-IsReparsePoint -Path $manifestPath)) {
        Remove-Item -LiteralPath $manifestPath -Force
        $removed++
    }
    $installTracePath = Join-Path $dataDir "SKSE\Plugins\TrueBloodDovahkiin\install_trace.log"
    if ((Test-Path -LiteralPath $installTracePath) -and -not (Test-IsReparsePoint -Path $installTracePath)) {
        Remove-Item -LiteralPath $installTracePath -Force
        $removed++
    }

    $dirsToPrune = @(
        (Join-Path $dataDir "SKSE\Plugins\TrueBloodDovahkiin"),
        (Join-Path $dataDir "Sound\Voice\TrueBloodDovahkiin.esl")
    )
    foreach ($d in $dirsToPrune) {
        if (Test-Path -LiteralPath $d) {
            if (Test-IsReparsePoint -Path $d) {
                Write-TraceLog "Blocked reparse point directory prune: $d" "WARN"
                continue
            }
            Remove-Item -LiteralPath $d -Recurse -Force
        }
    }
    return $removed
}

function Invoke-CleanInstall {
    param([string]$TargetSkyrim)
    $rep = Get-PreflightReport -TargetSkyrim $TargetSkyrim
    Show-PreflightReport -Report $rep

    if (-not $rep.SkyrimExists -or -not $rep.SkseLoaderExists -or -not $rep.SkseParityOk -or -not $rep.AddressLibParityOk) {
        throw "Preflight failed: Skyrim/SKSE64/Address Library prerequisites are not satisfied."
    }
    if ($rep.SkyrimRunning) {
        throw "SkyrimSE.exe is currently running! Close Skyrim before installing."
    }
    if (-not $rep.StagedComplete) {
        throw "Repo staged build is incomplete. Run [6] Rebuild Release from Source first."
    }

    Write-TraceLog "Starting Clean Install v$Version -> $TargetSkyrim (Skyrim v$($rep.SkyrimVersion), running=$($rep.SkyrimRunning))"
    Write-Host "[Clean Install] Creating automatic pre-install backup..." -ForegroundColor Cyan
    [void](Invoke-BackupState -Tag "pre-install" -TargetSkyrim $TargetSkyrim)

    $appearancePath = Join-Path $TargetSkyrim "Data\SKSE\Plugins\TrueBloodDovahkiin\DragonbornAppearance.json"
    $savedAppearanceBytes = $null
    if ((Test-Path -LiteralPath $appearancePath) -and -not (Test-IsReparsePoint -Path $appearancePath)) {
        $savedAppearanceBytes = [System.IO.File]::ReadAllBytes($appearancePath)
    }

    Write-Host "[Clean Install] Purging any prior TrueBloodDovahkiin installation..." -ForegroundColor Cyan
    $purged = Remove-TrackedInstallFiles -TargetSkyrim $TargetSkyrim
    Write-TraceLog "Purged $purged prior file(s) before deploying clean payload."

    $dataDir = Join-Path $TargetSkyrim "Data"
    $payload = Get-StagedPayloadFiles
    $manifestEntries = New-Object System.Collections.Generic.List[object]

    Write-Host "[Clean Install] Deploying $($payload.Count) verified files to $dataDir..." -ForegroundColor Cyan
    $traceLines = New-Object System.Collections.Generic.List[string]
    $traceLines.Add("=== True Blood Dovahkiin v$Version Clean Install Trace ($(Get-Date -Format 'o')) ===")
    $traceLines.Add("Target: $TargetSkyrim (SkyrimSE v$($rep.SkyrimVersion))")
    foreach ($rel in $payload) {
        $src = Join-Path $StagedDataRoot $rel
        $dst = Join-Path $dataDir $rel
        $dstParent = Split-Path -Parent $dst
        if (-not (Test-Path $dstParent)) {
            New-Item -ItemType Directory -Path $dstParent -Force | Out-Null
        }
        Copy-Item -Path $src -Destination $dst -Force

        $srcHash = Get-Sha256Hex $src
        $dstHash = Get-Sha256Hex $dst
        if ($srcHash -ne $dstHash) {
            Write-TraceLog "Hash verification mismatch on deployed file: $dst" "ERROR"
            throw "Hash verification mismatch on deployed file: $dst"
        }
        $sz = (Get-Item $dst).Length
        $traceLines.Add("DEPLOYED | $rel | $sz bytes | sha256=$dstHash")
        Write-TraceLog "DEPLOYED $rel ($sz bytes, sha256=$dstHash)"
        $manifestEntries.Add([ordered]@{
            relativePath = $rel
            size         = $sz
            sha256       = $dstHash
        })
    }

    $manifestObj = [ordered]@{
        modName        = "True Blood Dovahkiin"
        version        = $Version
        installedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
        skyrimVersion  = $rep.SkyrimVersion
        pluginsTxt     = $PluginsTxtPath
        files          = $manifestEntries
    }
    $manifestPath = Join-Path $dataDir "SKSE\Plugins\TrueBloodDovahkiin\install_manifest.json"
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($manifestPath, ($manifestObj | ConvertTo-Json -Depth 5), $utf8NoBom)

    Set-PluginsTxtEslState -Enable $true
    Write-TraceLog "Updated $PluginsTxtPath with *TrueBloodDovahkiin.esl"

    $installTracePath = Join-Path $dataDir "SKSE\Plugins\TrueBloodDovahkiin\install_trace.log"
    [System.IO.File]::WriteAllLines($installTracePath, $traceLines.ToArray(), $utf8NoBom)

    if ($null -ne $savedAppearanceBytes) {
        $restoreParent = Split-Path -Parent $appearancePath
        if (-not (Test-Path $restoreParent)) {
            New-Item -ItemType Directory -Path $restoreParent -Force | Out-Null
        }
        [System.IO.File]::WriteAllBytes($appearancePath, $savedAppearanceBytes)
        Write-TraceLog "Preserved user sculpted DragonbornAppearance.json across Clean Install."
        Write-Host "  [PRESERVED] Restored custom DragonbornAppearance.json." -ForegroundColor DarkCyan
    }

    $post = Get-PreflightReport -TargetSkyrim $TargetSkyrim
    if (-not ($post.InstalledManifest -and $post.InstalledFilesOk -and $post.EslActiveInPlugins)) {
        Write-TraceLog "Post-install verification failed!" "ERROR"
        throw "Post-install verification failed!"
    }

    Write-TraceLog "Clean Install SUCCESS: $($payload.Count) files verified + *TrueBloodDovahkiin.esl active."
    Write-Host "[Clean Install] SUCCESS! $($payload.Count) files verified + *TrueBloodDovahkiin.esl active." -ForegroundColor Green
    Write-Host "  Trace Log    : $ManagerLogPath" -ForegroundColor Gray
    Write-Host "  Mid-Save Tip : Drop into any save! Existing saves prompt before adopting; Ctrl+F8 opens Config." -ForegroundColor Gray
    Write-Host "  Safe Remove  : Use Ctrl+F8 -> Prepare Clean Uninstall (or 'tbduninstall') before uninstalling mid-run." -ForegroundColor Gray
}

function Invoke-CleanUninstall {
    param([string]$TargetSkyrim, [bool]$SkipPrompt)
    $rep = Get-PreflightReport -TargetSkyrim $TargetSkyrim
    Show-PreflightReport -Report $rep

    if ($rep.SkyrimRunning) {
        throw "SkyrimSE.exe is currently running! Close Skyrim before uninstalling."
    }

    if (-not $SkipPrompt) {
        Write-Host "REMINDER: If uninstalling mid-playthrough, run 'Ctrl+F8 -> Prepare Clean Uninstall' (or 'tbduninstall')" -ForegroundColor Yellow
        Write-Host "and save your game before exiting Skyrim so vanilla Main Quests and Word Walls are restored." -ForegroundColor Yellow
        $ans = Read-Host "Proceed with surgical Clean Uninstall? (Y/N)"
        if ($ans -notin @("Y", "y", "YES", "yes")) {
            Write-Host "Uninstall cancelled." -ForegroundColor Gray
            return
        }
    }

    Write-TraceLog "Starting Clean Uninstall from $TargetSkyrim"
    Write-Host "[Clean Uninstall] Backing up Saves & plugins.txt..." -ForegroundColor Cyan
    [void](Invoke-BackupState -Tag "pre-uninstall" -TargetSkyrim $TargetSkyrim)

    $count = Remove-TrackedInstallFiles -TargetSkyrim $TargetSkyrim
    Set-PluginsTxtEslState -Enable $false

    $post = Get-PreflightReport -TargetSkyrim $TargetSkyrim
    if ($post.InstalledDllPresent -or $post.InstalledEslPresent -or $post.EslActiveInPlugins) {
        Write-TraceLog "Clean Uninstall detected leftover plugin files or plugins.txt entry!" "ERROR"
        throw "Clean Uninstall verification detected leftover plugin files or plugins.txt entry!"
    }

    Write-TraceLog "Clean Uninstall COMPLETE: removed $count files and deactivated *TrueBloodDovahkiin.esl."
    Write-Host "[Clean Uninstall] COMPLETE! Removed $count files and deactivated *TrueBloodDovahkiin.esl." -ForegroundColor Green
    Write-Host "  If you uninstalled mid-campaign without running 'tbduninstall', vanilla fallback console tip:" -ForegroundColor Gray
    Write-Host "    startquest MQ102   (or whichever MQ stage you paused at -- zero Papyrus/save corruption!)." -ForegroundColor Gray
}

function Invoke-PlaySkyrim {
    param([string]$TargetSkyrim)
    $rep = Get-PreflightReport -TargetSkyrim $TargetSkyrim
    if (-not $rep.SkyrimExists -or -not $rep.SkseLoaderExists -or -not $rep.SkseParityOk -or -not $rep.AddressLibParityOk) {
        Show-PreflightReport -Report $rep
        throw "Cannot launch: SKSE64 / Skyrim preflight check failed."
    }
    if ($rep.SkyrimRunning) {
        Write-Host "[Play] SkyrimSE.exe is already running." -ForegroundColor Yellow
        return
    }
    if (-not ($rep.InstalledFilesOk -and $rep.EslActiveInPlugins)) {
        Write-Host "[WARNING] True Blood Dovahkiin is not cleanly installed/active right now." -ForegroundColor Yellow
        Write-Host "Launching skse64_loader.exe anyway -- run [2] Clean Install if you want the mod active." -ForegroundColor Yellow
    }
    $loader = Join-Path $TargetSkyrim "skse64_loader.exe"
    Write-TraceLog "Launching Skyrim via $loader (installedOk=$($rep.InstalledFilesOk), eslActive=$($rep.EslActiveInPlugins))"
    Write-Host "[Play] Launching $loader..." -ForegroundColor Green
    Start-Process -FilePath $loader -WorkingDirectory $TargetSkyrim
}

function Invoke-RebuildFromSource {
    Write-Host "[Rebuild] Generating TrueBloodDovahkiin.esl..." -ForegroundColor Cyan
    python (Join-Path $RepoRoot "scripts\Build-TrueBloodEsl.py")
    if ($LASTEXITCODE -ne 0) { throw "Build-TrueBloodEsl.py failed with $LASTEXITCODE" }

    & (Join-Path $RepoRoot "scripts\Build-Project.ps1") -Preset release
    if ($LASTEXITCODE -ne 0) { throw "Build-Project.ps1 failed with $LASTEXITCODE" }
}

$resolvedSkyrim = Resolve-SkyrimPath -Explicit $SkyrimDir

if ($Action -ne "menu") {
    Write-TraceLog "CLI invocation: Action=$Action SkyrimDir='$resolvedSkyrim'"
    switch ($Action) {
        "preflight" { Show-PreflightReport -Report (Get-PreflightReport -TargetSkyrim $resolvedSkyrim) }
        "backup"    { [void](Invoke-BackupState -Tag "manual" -TargetSkyrim $resolvedSkyrim) }
        "install"   { Invoke-CleanInstall -TargetSkyrim $resolvedSkyrim }
        "uninstall" { Invoke-CleanUninstall -TargetSkyrim $resolvedSkyrim -SkipPrompt ($Force.IsPresent) }
        "play"      { Invoke-PlaySkyrim -TargetSkyrim $resolvedSkyrim }
        "rebuild"   { Invoke-RebuildFromSource }
        "logs"      { Show-RecentTraceLogs }
    }
    exit 0
}

Write-TraceLog "Opened interactive manager menu (SkyrimDir='$resolvedSkyrim')."
while ($true) {
    $rep = Get-PreflightReport -TargetSkyrim $resolvedSkyrim
    Show-PreflightReport -Report $rep
    Write-Host "  [1] Play Skyrim (via skse64_loader.exe)" -ForegroundColor White
    Write-Host "  [2] Clean Install / Update True Blood Dovahkiin v$Version" -ForegroundColor White
    Write-Host "  [3] Clean Uninstall / Remove from Skyrim" -ForegroundColor White
    Write-Host "  [4] Re-run Preflight & Health Diagnostics" -ForegroundColor White
    Write-Host "  [5] Backup Skyrim Saves & plugins.txt Now" -ForegroundColor White
    Write-Host "  [6] Rebuild ESL + Release DLL + CTest from Source" -ForegroundColor White
    Write-Host "  [7] View Recent Trace Logs (Installer + Skyrim Plugin)" -ForegroundColor White
    Write-Host "  [0] Exit" -ForegroundColor DarkGray
    Write-Host ""
    $choice = Read-Host "Select an option"

    try {
        Write-TraceLog "Menu choice selected: [$choice]"
        switch ($choice) {
            "1" { Invoke-PlaySkyrim -TargetSkyrim $resolvedSkyrim }
            "2" { Invoke-CleanInstall -TargetSkyrim $resolvedSkyrim }
            "3" { Invoke-CleanUninstall -TargetSkyrim $resolvedSkyrim -SkipPrompt $false }
            "4" { }
            "5" { [void](Invoke-BackupState -Tag "manual" -TargetSkyrim $resolvedSkyrim) }
            "6" { Invoke-RebuildFromSource }
            "7" { Show-RecentTraceLogs }
            "0" { Write-TraceLog "Exited interactive menu."; exit 0 }
            default { Write-Host "Invalid choice." -ForegroundColor Yellow }
        }
    }
    catch {
        Write-TraceLog "Menu action [$choice] error: $($_.Exception.Message)" "ERROR"
        Write-Host "[ERROR] $($_.Exception.Message)" -ForegroundColor Red
    }
    Write-Host ""
    Read-Host "Press Enter to continue" | Out-Null
}
