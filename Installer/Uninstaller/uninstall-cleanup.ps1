# PROBHAT FERI WINDOWS — Safe Uninstaller Cleanup Script
param(
    [switch]$RemoveUserData
)

$ErrorActionPreference = "Stop"

# Gracefully close ProbhatFeri settings/tray app if running.
Get-Process -Name "ProbhatFeri" -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Host "Stopping ProbhatFeri process (PID $($_.Id))..."
    $_.CloseMainWindow() | Out-Null
    if (-not $_.WaitForExit(3000)) {
        Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
    }
}

# Unregister TSF IME COM DLL.
$unregScript = Join-Path $PSScriptRoot "..\IMERegistration\unregister-ime.ps1"
if (Test-Path $unregScript) {
    & $unregScript
}

# Optionally remove user preferences ONLY when explicitly requested.
if ($RemoveUserData) {
    $prefsDir = Join-Path $env:APPDATA "ProbhatFeri"
    if (Test-Path $prefsDir) {
        Remove-Item -Path $prefsDir -Recurse -Force
        Write-Host "Removed user preferences directory: $prefsDir"
    }
}

Write-Host "Cleanup complete. Windows system fonts and pre-existing user fonts were not modified."
