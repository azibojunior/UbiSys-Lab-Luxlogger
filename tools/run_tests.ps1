<#
.SYNOPSIS
  Builds the unit tests in tests/ and runs them in the MPLAB simulator (no board needed).

.DESCRIPTION
  Every tests/test_<name>.c is compiled for the PIC24, loaded into the PIC24
  simulator of the MPLAB command-line debugger (MDB) and run until it calls
  TestsFinished(). The test program leaves its results in global variables,
  which are read back:
    testDone == 0xA5A5 (42405)  all tests ran
    testsFailed == 0            all checks passed
    firstFailedLine             source line of the first failed check

  Optional lines in the comment header of a test file:
    TEST-SOURCES:  files to compile with the test (default: <Name>.c)
    TEST-INCLUDES: extra include directories
    TEST-DEFINES:  macros for all sources of the test, e.g. STORAGE_BUFFER_SAMPLES=16
    TEST-PRINT:    extra global variables to show (diagnostics)
    TEST-WAIT:     longest time to wait for the test in milliseconds (default 10000)
  Paths are relative to the project folder.

  As a self check, every test is also built once with FORCE_FAIL, which adds a
  failing check; that run must be reported as failed, otherwise the runner
  itself is broken.

  Windows only.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\run_tests.ps1
  powershell -ExecutionPolicy Bypass -File tools\run_tests.ps1 -Only test_luxfile
#>
param(
    [string]$Only = ""      # run only this test, e.g. -Only test_luxfile
)

$ErrorActionPreference = "Stop"
$projectDir = Split-Path -Parent $PSScriptRoot
$device = "PIC24FJ256GB106"
$defaultRunMilliseconds = 10000     # upper limit per run; a test can ask for more with TEST-WAIT

$mplab = Get-ChildItem "C:\Program Files\Microchip\MPLABX" -Directory | Sort-Object Name -Descending | Select-Object -First 1
$mdb = Join-Path $mplab.FullName "mplab_platform\bin\mdb.bat"
$pack = Get-ChildItem (Join-Path $mplab.FullName "packs\Microchip\PIC24F-GA-GB_DFP") -Directory | Sort-Object Name -Descending | Select-Object -First 1
$dfp = (Join-Path $pack.FullName "xc16") -replace '\\', '/'
$cc = @(Get-ChildItem "C:\Program Files\Microchip\xc-dsc\*\bin\xc-dsc-gcc.exe" -ErrorAction SilentlyContinue) +
      @(Get-ChildItem "C:\Program Files\Microchip\xc16\*\bin\xc16-gcc.exe" -ErrorAction SilentlyContinue) |
      Sort-Object FullName -Descending | Select-Object -First 1
if ($null -eq $cc) { throw "No XC-DSC or XC16 compiler found." }

$outDir = Join-Path $projectDir "build\tests"
New-Item -ItemType Directory -Force $outDir | Out-Null

# Reads "TEST-<key>: a b c" from the test file; returns the words or $null.
function Get-TestOption([string]$text, [string]$key) {
    $m = [regex]::Match($text, "TEST-${key}:\s*([^\r\n]*)")
    if ($m.Success) { return ($m.Groups[1].Value.Trim() -split '\s+') | Where-Object { $_ -ne "" } }
    return $null
}

function Invoke-Test([string]$testFile, [string[]]$sources, [string[]]$includes, [string[]]$printVars,
                     [string]$name, [string[]]$extraFlags, [int]$runMilliseconds) {
    $elf = Join-Path $outDir "$name.elf"
    $ccArgs = @("-mcpu=24FJ256GB106", "-mdfp=$dfp", "-omf=elf", "-g", "-O0", "-Wall") + $extraFlags
    foreach ($inc in $includes) { $ccArgs += "-I" + (Join-Path $projectDir $inc) }
    $ccArgs += @($testFile) + ($sources | ForEach-Object { Join-Path $projectDir $_ })
    $ccArgs += @("-o", $elf, "-Wl,--script=p24FJ256GB106.gld,--heap=0")
    # The compiler writes informational text to stderr; only the exit code counts.
    $previous = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $compile = & $cc.FullName @ccArgs 2>&1
    $compileExit = $LASTEXITCODE
    $ErrorActionPreference = $previous
    if ($compileExit -ne 0) { $compile | ForEach-Object { Write-Host "  $_" }; return $null }
    $compile | Where-Object { "$_" -match 'warning' -and "$_" -notmatch 'mla_' } | ForEach-Object { Write-Host "  $_" }

    $vars = @("testDone", "testsRun", "testsFailed", "firstFailedLine") + $printVars
    $commands = Join-Path $outDir "$name.mdb.txt"
    # "wait" returns as soon as the breakpoint in TestsFinished() is hit; the
    # time is only the upper limit for a test that hangs.
    (@("device $device", "hwtool sim", "program $name.elf", "break TestsFinished", "run", "wait $runMilliseconds", "halt") +
     ($vars | ForEach-Object { "print $_" }) + @("quit")) | Set-Content $commands -Encoding ascii
    Push-Location $outDir
    try { $output = & cmd /c "`"$mdb`" `"$name.mdb.txt`" 2>&1" } finally { Pop-Location }

    # MDB prints "name=" on one line and the value on the next one.
    $values = @{}
    for ($i = 0; $i -lt $output.Count - 1; $i++) {
        if ($output[$i] -match '^([A-Za-z_]\w*)=$' -and $vars -contains $Matches[1]) {
            $values[$Matches[1]] = [int]($output[$i + 1].Trim())
        }
    }
    return $values
}

$allOk = $true
foreach ($test in Get-ChildItem (Join-Path $projectDir "tests") -Filter "test_*.c") {
    if ($Only -ne "" -and $test.BaseName -ne $Only) { continue }
    $text = Get-Content $test.FullName -Raw
    $sources = Get-TestOption $text "SOURCES"
    if ($null -eq $sources) {
        $moduleName = $test.BaseName.Substring(5)                   # test_luxcsv -> luxcsv
        $module = Get-ChildItem $projectDir -Filter "*.c" | Where-Object { $_.BaseName -ieq $moduleName } | Select-Object -First 1
        if ($null -eq $module) { Write-Host "$($test.Name): no module $moduleName.c found" -ForegroundColor Red; $allOk = $false; continue }
        $sources = @($module.Name)
    }
    # @(...) of "nothing" would be an array with one $null element: filter it out.
    $includes = @(Get-TestOption $text "INCLUDES" | Where-Object { $_ })
    $printVars = @(Get-TestOption $text "PRINT" | Where-Object { $_ })
    $wait = @(Get-TestOption $text "WAIT" | Where-Object { $_ })
    $defines = @(Get-TestOption $text "DEFINES" | Where-Object { $_ } | ForEach-Object { "-D$_" })
    $runMs = if ($wait.Count -gt 0) { [int]$wait[0] } else { $defaultRunMilliseconds }

    $r = Invoke-Test $test.FullName $sources $includes $printVars $test.BaseName $defines $runMs
    $ok = $r -and $r.testDone -eq 42405 -and $r.testsFailed -eq 0 -and $r.testsRun -gt 0
    if ($ok) {
        Write-Host ("{0}: OK ({1} checks)" -f $test.Name, $r.testsRun) -ForegroundColor Green
    } else {
        Write-Host ("{0}: FAILED (done={1}, run={2}, failed={3}, first failed line={4})" -f $test.Name, $r.testDone, $r.testsRun, $r.testsFailed, $r.firstFailedLine) -ForegroundColor Red
        $allOk = $false
    }
    foreach ($v in $printVars) { if ($r) { Write-Host ("  {0} = {1}" -f $v, $r[$v]) } }

    $self = Invoke-Test $test.FullName $sources $includes @() "$($test.BaseName)_selfcheck" ($defines + @("-DFORCE_FAIL")) $runMs
    if (-not ($self -and $self.testDone -eq 42405 -and $self.testsFailed -eq 1)) {
        Write-Host "  self check FAILED: a deliberately failing check was not detected" -ForegroundColor Red
        $allOk = $false
    } else {
        Write-Host "  self check OK: a deliberately failing check is detected"
    }
}

if ($allOk) { Write-Host "ALL TESTS PASSED" -ForegroundColor Green; exit 0 } else { exit 1 }
