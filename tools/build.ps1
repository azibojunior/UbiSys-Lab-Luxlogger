<#
.SYNOPSIS
  Builds the MPLAB X project from the command line (clean build).

.DESCRIPTION
  Regenerates the makefiles from nbproject/configurations.xml and runs a clean
  build, so the hex file always matches the current source code.

  -FastClock builds the fast test variant: the clock stub runs 60 times
  faster (one simulated minute per second, a full day in 24 minutes). The
  build is always clean because make does not notice a changed compiler
  option by itself.

  Windows only. Result: dist\default\production\<folder>.production.hex

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\build.ps1
  powershell -ExecutionPolicy Bypass -File tools\build.ps1 -FastClock
#>
param(
    [switch]$FastClock
)

$ErrorActionPreference = "Stop"
$projectDir = Split-Path -Parent $PSScriptRoot

$mplab = Get-ChildItem "C:\Program Files\Microchip\MPLABX" -Directory -ErrorAction SilentlyContinue |
         Sort-Object Name -Descending | Select-Object -First 1
if ($null -eq $mplab) { throw "MPLAB X not found under C:\Program Files\Microchip\MPLABX" }
$generator = Join-Path $mplab.FullName "mplab_platform\bin\prjMakefilesGenerator.bat"
$make      = Join-Path $mplab.FullName "gnuBins\GnuWin32\bin\make.exe"

$extra = ""
if ($FastClock) { $extra = "-DCLOCK_STUB_SPEEDUP=60" }

Write-Host ("Building {0} ({1}) ..." -f (Split-Path -Leaf $projectDir), $(if ($FastClock) { "FAST CLOCK x60" } else { "normal clock" }))
Push-Location $projectDir
try {
    & cmd /c "`"$generator`" `"$projectDir@default`" >nul 2>&1"
    & cmd /c "`"$make`" -f nbproject/Makefile-default.mk CONF=default clean >nul 2>&1"
    $log = & cmd /c "`"$make`" -f nbproject/Makefile-default.mk CONF=default build MP_EXTRA_CC_PRE=$extra 2>&1"
    $exitCode = $LASTEXITCODE
} finally {
    Pop-Location
}

$log | Where-Object { $_ -match 'error|warning' -and $_ -notmatch 'lib/mla_' } | ForEach-Object { Write-Host "  $_" }
if ($exitCode -ne 0) { throw "Build failed (exit code $exitCode)." }

# Make sure the option really reached the compiler for the clock and the UI.
$clockLine = $log | Where-Object { $_ -match '\sClock\.c\s' } | Select-Object -First 1
$fastInBuild = $clockLine -match 'CLOCK_STUB_SPEEDUP=60'
if ($FastClock -ne $fastInBuild) {
    throw "Clock option mismatch: requested FastClock=$FastClock, but Clock.c was compiled with fast clock=$fastInBuild."
}

$log | Where-Object { $_ -match 'Total "(program|data)" memory used' } | ForEach-Object { Write-Host ("  " + $_.Trim()) }
$hex = Join-Path $projectDir ("dist\default\production\{0}.production.hex" -f (Split-Path -Leaf $projectDir))
Write-Host "BUILD OK: $hex" -ForegroundColor Green
