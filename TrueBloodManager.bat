@echo off
setlocal
title True Blood Dovahkiin v1.2.0 - Installer and Launcher Manager
cd /d "%~dp0"

set "ACTION=%~1"
if "%ACTION%"=="" set "ACTION=menu"

if /I "%ACTION%"=="build" set "ACTION=rebuild"

set "ALLOWED=0"
for %%A in (menu play install uninstall preflight backup rebuild logs) do (
    if /I "%ACTION%"=="%%A" set "ALLOWED=1"
)
if "%ALLOWED%"=="0" (
    echo [TrueBloodManager] Invalid action specified. Allowed: menu, play, install, uninstall, preflight, backup, rebuild, logs
    exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\Manage-TrueBlood.ps1" -Action "%ACTION%"
set "RC=%ERRORLEVEL%"

if /I "%ACTION%"=="menu" (
    if %RC% NEQ 0 (
        echo.
        echo [TrueBloodManager] Exited with error code %RC%.
        pause
    )
)
exit /b %RC%
