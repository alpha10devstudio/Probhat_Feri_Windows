# PROBHAT FERI WINDOWS — TSF IME Registration Script
# Requires Administrator privileges.
param(
    [Parameter(Mandatory = $false)]
    [string]$DllPath = (Join-Path $PSScriptRoot "..\bin\ProbhatFeriIme.dll")
)

$ErrorActionPreference = "Stop"
$resolved = [System.IO.Path]::GetFullPath($DllPath)

if (-not (Test-Path $resolved)) {
    throw "ProbhatFeriIme.dll not found at: $resolved"
}

Write-Host "Registering TSF COM server: $resolved"
$proc = Start-Process -FilePath "regsvr32.exe" -ArgumentList "/s", "`"$resolved`"" -Wait -PassThru
if ($proc.ExitCode -ne 0) {
    throw "regsvr32 failed with exit code $($proc.ExitCode). Ensure this script runs elevated (Run as Administrator)."
}

Write-Host "Successfully registered PROBHAT FERI TSF IME."
