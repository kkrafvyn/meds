[CmdletBinding()]
param(
    [string]$WorkspacePath = "$HOME\mdp-zephyr",
    [string]$Board = 'esp32s3_devkitc/esp32s3/procpu',
    [string]$BuildDirectory = '',
    [switch]$MB01,
    [switch]$BMON01
)

$ErrorActionPreference = 'Stop'
$App = (Resolve-Path (Join-Path $PSScriptRoot '..\app')).Path
$West = Join-Path $WorkspacePath '.venv\Scripts\west.exe'
$Python = Join-Path $WorkspacePath '.venv\Scripts\python.exe'
if (-not (Test-Path -LiteralPath $West)) { throw 'The configured Zephyr workspace is missing its build tools.' }
& $Python (Join-Path $PSScriptRoot 'libraries.py') check --workspace $WorkspacePath
if ($LASTEXITCODE -ne 0) { throw 'Pinned core dependencies differ; run scripts/libraries.py status and review before building.' }
if ($BMON01 -and -not $MB01) { throw 'BMON01 requires the exact MB01 board configuration.' }
if ($MB01 -and $Board -ne 'esp32s3_devkitc/esp32s3/procpu') { throw 'MB01 currently targets the ESP32-S3 PROCPU board only.' }
if (-not $BuildDirectory) {
    $Variant = if ($BMON01) { 'mb01-bmon01' } elseif ($MB01) { 'mb01' } else { 'reference' }
    $BuildDirectory = Join-Path $WorkspacePath "builds\mdp-$Variant"
}
$BuildDirectory = [System.IO.Path]::GetFullPath($BuildDirectory)
if ($BuildDirectory -eq $App -or $BuildDirectory.StartsWith($App + [System.IO.Path]::DirectorySeparatorChar)) {
    throw 'Choose a separate build-output directory outside the application source.'
}
$Ninja = Get-Command ninja -ErrorAction SilentlyContinue
if (-not $Ninja) {
    $VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $VsWhere) {
        $VsRoot = & $VsWhere -latest -property installationPath
        $Candidate = Join-Path $VsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'
        if (Test-Path -LiteralPath $Candidate) { $Ninja = Get-Item -LiteralPath $Candidate }
    }
}
if (-not $Ninja) { throw 'Ninja is required for the target build. Install the Zephyr build dependencies first.' }
$NinjaPath = if ($Ninja.Source) { $Ninja.Source } else { $Ninja.FullName }
$Overlay = @((Join-Path $App 'boards\esp32s3_devkitc_esp32s3_procpu.overlay'))
$ExtraConfig = @()
if ($MB01) {
    $Overlay += Join-Path $App 'boards\mdp_mb01_reva1.overlay'
    $ExtraConfig += Join-Path $App 'boards\mdp_mb01_reva1.conf'
}
if ($BMON01) { $Overlay += Join-Path $App 'boards\mdp_bmon01_reva1.overlay' }
$Overlay = @($Overlay | ForEach-Object { $_.Replace('\', '/') })
$ExtraConfig = @($ExtraConfig | ForEach-Object { $_.Replace('\', '/') })
$NinjaPath = $NinjaPath.Replace('\', '/')
$CMakeArgs = @('-G', 'Ninja', "-DCMAKE_MAKE_PROGRAM=$NinjaPath", '-DMDP_PROFILE=reference')
if ($Board -eq 'esp32s3_devkitc/esp32s3/procpu') { $CMakeArgs += "-DDTC_OVERLAY_FILE=$($Overlay -join ';')" }
if ($ExtraConfig.Count) { $CMakeArgs += "-DEXTRA_CONF_FILE=$($ExtraConfig -join ';')" }
$PreviousPath = $env:PATH
Push-Location $WorkspacePath
try {
    $env:PATH = (Join-Path $WorkspacePath '.venv\Scripts') + ';' + (Split-Path $NinjaPath) + ';' + $PreviousPath
    & $West build -b $Board -d $BuildDirectory $App -- @CMakeArgs
    if ($LASTEXITCODE -ne 0) { throw "Target build failed with exit code $LASTEXITCODE" }
    $Manifest = [ordered]@{
        board = $Board
        source = $App
        variant = if ($BMON01) { 'MB01 revA1 + BMON01 revA1 engineering' } elseif ($MB01) { 'MB01 revA1 engineering' } else { 'DevKitC reference' }
        overlays = $Overlay
        configuration = $ExtraConfig
        hardware_boot_verified = $false
        clinical_or_manufacturing_release = $false
        flashed = $false
        artifacts = @('zephyr.elf', 'zephyr.bin') | ForEach-Object {
            $Artifact = Join-Path $BuildDirectory "zephyr\$_"
            if (Test-Path -LiteralPath $Artifact) { @{ name = $_; sha256 = (Get-FileHash -LiteralPath $Artifact -Algorithm SHA256).Hash } }
        }
    }
    $Manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $BuildDirectory 'MDP_BUILD_MANIFEST.json') -Encoding utf8
    Write-Host 'Engineering image built. No device was flashed.'
}
finally {
    $env:PATH = $PreviousPath
    Pop-Location
}
