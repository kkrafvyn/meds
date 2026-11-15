param(
    [Parameter(Mandatory=$true)][string]$Board,
    [Parameter(Mandatory=$true)][string]$SigningKey,
    [Parameter(Mandatory=$true)][string]$SlotSize,
    [string]$HeaderSize = "0x200",
    [string]$Profile = "reference",
    [string]$BuildDir = "build-mdp-signed"
)
$ErrorActionPreference = "Stop"
if (-not (Test-Path -LiteralPath $SigningKey -PathType Leaf)) {
    throw "Signing key not found. Keep private signing keys outside the repository."
}
if ([string]::IsNullOrWhiteSpace($SlotSize)) { throw "SlotSize is required from the exact board flash layout." }
west build -p always -b $Board app -d $BuildDir -- -DMDP_PROFILE=$Profile -DEXTRA_CONF_FILE=app/prj_mcumgr_ota.conf
if ($LASTEXITCODE -ne 0) { throw "Zephyr build failed; image was not signed." }
west sign -d $BuildDir -t imgtool -- --key $SigningKey --header-size $HeaderSize --slot-size $SlotSize
if ($LASTEXITCODE -ne 0) { throw "MCUboot image signing failed." }
Write-Host "Signed image created in $BuildDir. Verify signature and boot chain on the exact target before deployment."
