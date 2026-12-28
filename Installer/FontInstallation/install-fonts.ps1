# PROBHAT FERI WINDOWS — License-Checked Font Installation Helper
# Only installs verified redistributable font binaries explicitly present in approved folders.
# Restricted (SutonnyMJ) and unverified (Nikosh) fonts are intentionally NEVER installed here.
param(
    [Parameter(Mandatory = $false)]
    [string]$FontsRoot = (Join-Path $PSScriptRoot "..\fonts")
)

$ErrorActionPreference = "Stop"

# Approved redistributable font directories only (strict licensing allowlist).
$allowedDirs = @(
    "NotoSansBengali",
    "HindSiliguri",
    "Inter",
    "Roboto"
)

if (-not (Test-Path $FontsRoot)) {
    Write-Host "No bundled font binaries present yet. Skipping font installation."
    exit 0
}

$winFontsDir = Join-Path $env:WINDIR "Fonts"
$installedCount = 0

foreach ($dirName in $allowedDirs) {
    $subDir = Join-Path $FontsRoot $dirName
    if (-not (Test-Path $subDir)) { continue }

    $fontFiles = Get-ChildItem -Path $subDir -Include "*.ttf", "*.otf", "*.ttc" -File -Recurse
    foreach ($file in $fontFiles) {
        $dest = Join-Path $winFontsDir $file.Name
        if (Test-Path $dest) {
            Write-Host "Skipping already-installed font: $($file.Name)"
            continue
        }
        Copy-Item -Path $file.FullName -Destination $dest -Force
        $installedCount++
        Write-Host "Copied approved font: $($file.Name)"
    }
}

Write-Host "Font helper finished. Installed $installedCount new approved font file(s)."
Write-Host "Note: SutonnyMJ (proprietary) and Nikosh (unverified) are excluded from automatic bundling."
