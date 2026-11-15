[CmdletBinding()]
param(
    [string]$BuildRoot = "$PSScriptRoot\..\..\build\boards",
    [ValidateSet('reference', 'p01_sepsis')]
    [string]$Profile = "reference",
    [string[]]$Only = @(),
    [switch]$IncludeOptional,
    [switch]$IncludeVirtual,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$MatrixPath = Join-Path $RepoRoot 'boards\board_matrix.json'
$AppPath = Join-Path $RepoRoot 'app'
$Matrix = Get-Content -Raw -Path $MatrixPath | ConvertFrom-Json
$P01Target = 'esp32s3_devkitc/esp32s3/procpu'

if ($Profile -eq 'p01_sepsis') {
    if ($Only.Count -gt 0 -and ($Only.Count -ne 1 -or ($Only[0] -notin @('esp32s3_devkitc_esp32s3_procpu', $P01Target)))) {
        throw "The p01_sepsis profile currently has only one board overlay: $P01Target. Build only that target."
    }
    if ($IncludeOptional -or $IncludeVirtual) {
        throw 'The p01_sepsis profile cannot be built for companion-core or virtual targets. Use reference profile for the board matrix.'
    }
}

if (-not $DryRun -and -not (Get-Command west -ErrorAction SilentlyContinue)) {
    throw 'west was not found on PATH. Activate the Zephyr virtual environment first.'
}

New-Item -ItemType Directory -Force -Path $BuildRoot | Out-Null
$Results = @()

foreach ($Board in $Matrix.boards) {
    if ($Only.Count -gt 0 -and $Board.id -notin $Only -and $Board.build_target -notin $Only) {
        continue
    }
    if ($Board.build_tier -eq 'optional' -and -not $IncludeOptional) { continue }
    if ($Board.build_tier -eq 'virtual' -and -not $IncludeVirtual) { continue }
    if ($Profile -eq 'p01_sepsis' -and $Board.build_target -ne $P01Target) { continue }

    $BuildDir = Join-Path $BuildRoot $Board.id
    $CMakeArgs = @("-DMDP_PROFILE=$Profile")
    if ($Profile -eq 'p01_sepsis') {
        $BaseOverlay = Join-Path $AppPath 'boards\esp32s3_devkitc_esp32s3_procpu.overlay'
        $P01Overlay = Join-Path $AppPath 'boards\esp32s3_devkitc_p01_max30102.overlay'
        $P01Config = Join-Path $AppPath 'prj_p01.conf'
        $CMakeArgs += "-DEXTRA_CONF_FILE=$P01Config"
        $CMakeArgs += "-DDTC_OVERLAY_FILE=$BaseOverlay;$P01Overlay"
    }
    $Command = @('build', '-p', 'always', '-d', $BuildDir, '-b', $Board.build_target)
    if ($Board.build_mode -eq 'sysbuild') { $Command += '--sysbuild' }
    $Command += $AppPath
    $Command += '--'
    $Command += $CMakeArgs
    Write-Host "`n=== $($Board.board_name) [$($Board.build_target)] ===" -ForegroundColor Cyan
    if ($DryRun) {
        Write-Host ('west ' + ($Command -join ' '))
        $Results += [pscustomobject]@{ id=$Board.id; target=$Board.build_target; result='DRY-RUN' }
        continue
    }

    & west @Command
    if ($LASTEXITCODE -eq 0) {
        $Results += [pscustomobject]@{ id=$Board.id; target=$Board.build_target; result='BUILD-PASSED' }
    } else {
        $Results += [pscustomobject]@{ id=$Board.id; target=$Board.build_target; result="BUILD-FAILED ($LASTEXITCODE)" }
    }
}

$Results | Format-Table -AutoSize
$Failures = @($Results | Where-Object { $_.result -like 'BUILD-FAILED*' })
if ($Failures.Count -gt 0) {
    throw "$($Failures.Count) board build(s) failed. See the results above."
}
if ($Results.Count -eq 0) {
    throw 'No board targets selected. Check -Only, -IncludeOptional and -IncludeVirtual.'
}
Write-Host "Completed $($Results.Count) board build(s). Nothing was flashed." -ForegroundColor Green
