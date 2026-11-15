param(
    [Parameter(Mandatory = $true)][string]$BuildDir,
    [string]$Output = "artifact-manifest.json"
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $BuildDir)) {
    throw "Build directory not found: $BuildDir"
}
$files = Get-ChildItem -Path $BuildDir -Recurse -Include *.bin,*.elf,*.hex,*.signed.bin -ErrorAction SilentlyContinue |
    ForEach-Object {
        $hash = Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName
        [pscustomobject]@{
            path = $_.FullName
            sha256 = $hash.Hash
            length = $_.Length
        }
    }
$manifest = [pscustomobject]@{
    generated_utc = (Get-Date).ToUniversalTime().ToString('o')
    build_dir = (Resolve-Path $BuildDir).Path
    artifacts = @($files)
}
$manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $Output -Encoding UTF8
Write-Host "Wrote artifact manifest $Output ($($files.Count) files). Review hashes before release."
