# PROBHAT FERI WINDOWS — TSF IME Unregistration Script
# Requires Administrator privileges.
param(
    [Parameter(Mandatory = $false)]
    [string]$DllPath = (Join-Path $PSScriptRoot "..\bin\ProbhatFeriIme.dll")
)

$ErrorActionPreference = "Stop"
$resolved = [System.IO.Path]::GetFullPath($DllPath)

if (-not (Test-Path $resolved)) {
    Write-Warning "ProbhatFeriIme.dll not found at: $resolved. Skipping regsvr32 /u."
    exit 0
}

Write-Host "Unregistering TSF COM server: $resolved"
$proc = Start-Process -FilePath "regsvr32.exe" -ArgumentList "/u", "/s", "`"$resolved`"" -Wait -PassThru
if ($proc.ExitCode -ne 0) {
    Write-Warning "regsvr32 /u returned exit code $($proc.ExitCode)."
    exit $proc.ExitCode
}

Write-Host "Successfully unregistered PROBHAT FERI TSF IME."
