[CmdletBinding()]
param(
    [ValidateSet('reference', 'p01_sepsis')]
    [string]$Profile = 'reference',
    [string]$WorkspacePath = "$HOME\mdp-zephyr",
    [string]$Board = 'esp32s3_devkitc/esp32s3/procpu',
    [switch]$Flash,
    [switch]$Monitor
)

$ErrorActionPreference = 'Stop'
$West = Join-Path $WorkspacePath '.venv\Scripts\west.exe'
$App = Join-Path $WorkspacePath 'applications\mdp-os\app'

if (-not (Test-Path $West)) { throw "west not found at $West. Follow docs\BUILD_WINDOWS.md first." }
if (-not (Test-Path $App)) { throw "MDP-OS app not found at $App. Copy the project into the workspace as documented." }

Push-Location $WorkspacePath
try {
    $CMakeArgs = @("-DMDP_PROFILE=$Profile")
    if ($Board -eq 'esp32s3_devkitc/esp32s3/procpu') {
        $OverlayFiles = @((Join-Path $App 'boards\esp32s3_devkitc_esp32s3_procpu.overlay'))
        if ($Profile -eq 'p01_sepsis') {
            $OverlayFiles += (Join-Path $App 'boards\esp32s3_devkitc_p01_max30102.overlay')
            $P01Config = Join-Path $App 'prj_p01.conf'
            $CMakeArgs += "-DEXTRA_CONF_FILE=$P01Config"
        }
        $CMakeArgs += "-DDTC_OVERLAY_FILE=$($OverlayFiles -join ';')"
    }

    & $West build -p always -b $Board $App -- @CMakeArgs
    if ($LASTEXITCODE -ne 0) { throw "west build failed with exit code $LASTEXITCODE" }

    if ($Flash) {
        & $West flash
        if ($LASTEXITCODE -ne 0) { throw "west flash failed with exit code $LASTEXITCODE" }
    }

    if ($Monitor) {
        & $West espressif monitor
        if ($LASTEXITCODE -ne 0) { throw "serial monitor exited with code $LASTEXITCODE" }
    }
}
finally {
    Pop-Location
}
