param([switch]$CheckConfig)
$ErrorActionPreference = 'Stop'
$toolRoot = Join-Path $PSScriptRoot '.local/xpack-openocd-0.12.0-3'
$openocd = Join-Path $toolRoot 'bin/openocd.exe'
$scripts = Join-Path $toolRoot 'openocd/scripts'
$config = Join-Path $PSScriptRoot 'openocd-bluepill-azul.cfg'
if (!(Test-Path $openocd) -or !(Test-Path $scripts)) {
    throw 'Standalone OpenOCD missing. Run tools/install-openocd-azul.ps1 first.'
}
# OpenOCD writes normal status messages to stderr, including on success.
$ErrorActionPreference = 'Continue'
if ($CheckConfig) {
    # Shutdown during configuration: no USB connection, reset, or flash access.
    & $openocd -s $scripts -f $config -c shutdown
} else {
    Write-Output 'Starting Blue Pill OpenOCD (STLink Azul) on localhost:3333. Stop this console to close the server.'
    & $openocd -s $scripts -f $config
}
exit $LASTEXITCODE
