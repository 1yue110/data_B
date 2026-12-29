# Run all three members' self-tests for the B project.
# Usage (from anywhere):
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests/run_all_tests.ps1
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $env:TEMP ("btopo_selftests_" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

Push-Location $root
try {
    Write-Host '=== [1/3] core algorithm tests ==='
    $coreExe = Join-Path $buildDir 'test_core.exe'
    & g++ -std=c++17 -O2 'tests/test_core.cpp' 'B/graph.cpp' 'B/topo.cpp' -o $coreExe
    if ($LASTEXITCODE -ne 0) { throw 'core tests failed to compile' }
    & $coreExe
    if ($LASTEXITCODE -ne 0) { throw 'core tests failed' }

    Write-Host ''
    Write-Host '=== [2/3] display / IO tests ==='
    $displayExe = Join-Path $buildDir 'test_display.exe'
    & g++ -std=c++17 -O2 'tests/test_display.cpp' 'B/graph.cpp' 'B/topo.cpp' 'B/io.cpp' 'B/display.cpp' -o $displayExe
    if ($LASTEXITCODE -ne 0) { throw 'display tests failed to compile' }
    & $displayExe
    if ($LASTEXITCODE -ne 0) { throw 'display tests failed' }

    Write-Host ''
    Write-Host '=== [3/3] main menu integration tests ==='
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'tests\test_main.ps1')
    if ($LASTEXITCODE -ne 0) { throw 'main integration tests failed' }

    Write-Host ''
    Write-Host 'ALL B PROJECT SELF-TESTS PASSED'
}
finally {
    Pop-Location
    if (Test-Path -LiteralPath $buildDir) {
        Remove-Item -LiteralPath $buildDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}
