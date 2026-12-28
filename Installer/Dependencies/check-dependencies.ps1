# PROBHAT FERI WINDOWS — Runtime Dependency Check (Windows 10/11 x64)
$ErrorActionPreference = "Stop"

$os = [System.Environment]::OSVersion.Version
Write-Host "Detected OS version: $($os.Major).$($os.Minor).$($os.Build)"

if ($os.Major -lt 10) {
    throw "PROBHAT FERI WINDOWS requires Windows 10 or Windows 11."
}

if (-not [Environment]::Is64BitOperatingSystem) {
    throw "This package targets 64-bit (x64) Windows installations."
}

$sys32 = [Environment]::SystemDirectory
$vc140 = Join-Path $sys32 "vcruntime140.dll"
$vc140_1 = Join-Path $sys32 "vcruntime140_1.dll"

if ((Test-Path $vc140) -and (Test-Path $vc140_1)) {
    Write-Host "Microsoft Visual C++ x64 Runtime detected."
} else {
    Write-Warning "Visual C++ 2015-2022 Redistributable (x64) was not detected in System32."
    Write-Warning "Install from Microsoft's official Visual C++ Redistributable download page if ProbhatFeri.exe fails to launch."
}
