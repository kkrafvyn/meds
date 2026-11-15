[CmdletBinding()]
param(
    [string]$BuildDirectory = (Join-Path $PSScriptRoot 'build')
)

$ErrorActionPreference = 'Stop'
$SourceDirectory = $PSScriptRoot

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'CMake is required. Install CMake and reopen PowerShell.'
}

Write-Host 'Configuring MDP-OS host-side tests...'
& cmake -S $SourceDirectory -B $BuildDirectory
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed: $LASTEXITCODE" }

Write-Host 'Building host-side tests...'
& cmake --build $BuildDirectory --config Release
if ($LASTEXITCODE -ne 0) { throw "Host test build failed: $LASTEXITCODE" }

Write-Host 'Running host-side tests...'
& ctest --test-dir $BuildDirectory -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Host tests failed: $LASTEXITCODE" }

Write-Host 'MDP-OS host-side tests passed.' -ForegroundColor Green

Write-Host 'Validating MDP-OS board matrix...'
$Python = Get-Command py -ErrorAction SilentlyContinue
if ($Python) {
    & py -3.12 (Join-Path $SourceDirectory 'test_board_matrix.py')
    if ($LASTEXITCODE -ne 0) { throw "Board matrix validation failed: $LASTEXITCODE" }
} else {
    $Python = Get-Command python -ErrorAction SilentlyContinue
    if (-not $Python) { throw 'Python is required for board matrix validation.' }
    & python (Join-Path $SourceDirectory 'test_board_matrix.py')
    if ($LASTEXITCODE -ne 0) { throw "Board matrix validation failed: $LASTEXITCODE" }
}
