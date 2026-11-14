$ErrorActionPreference = 'Stop'
$localDir = Join-Path $PSScriptRoot '.local'
$archive = Join-Path $localDir 'xpack-openocd-0.12.0-3-win32-x64.zip'
$toolRoot = Join-Path $localDir 'xpack-openocd-0.12.0-3'
$url = 'https://github.com/xpack-dev-tools/openocd-xpack/releases/download/v0.12.0-3/xpack-openocd-0.12.0-3-win32-x64.zip'
$sha256 = '94b51be5e5b38ac1c5814972eee9b062f0805bcd3ecc3bad5190fd659f6a3ab3'
New-Item -ItemType Directory -Force -Path $localDir | Out-Null
if (!(Test-Path $archive)) {
    Invoke-WebRequest -UseBasicParsing $url -OutFile $archive
}
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $sha256) {
    throw "SHA256 mismatch: $archive. Download a fresh copy before retrying."
}
if (!(Test-Path $toolRoot)) {
    Expand-Archive -LiteralPath $archive -DestinationPath $localDir
}
Write-Output "Standalone OpenOCD ready: $toolRoot"
