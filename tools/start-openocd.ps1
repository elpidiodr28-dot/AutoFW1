param([string]$CubeIDE = $env:STM32CUBEIDE_HOME)
$ErrorActionPreference = 'Stop'
if (!$CubeIDE) {
    $installations = @(Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/headless-build.bat' -ErrorAction SilentlyContinue)
    if (!$installations.Count) { throw 'Set STM32CUBEIDE_HOME to the CubeIDE installation directory.' }
    $CubeIDE = $installations[-1].DirectoryName
}
$openocd = @(Get-ChildItem "$CubeIDE/plugins/*/tools/bin/openocd.exe" -ErrorAction SilentlyContinue)
$scripts = @(Get-Item "$CubeIDE/plugins/com.st.stm32cube.ide.mcu.debug.openocd_*/resources/openocd/st_scripts" -ErrorAction SilentlyContinue)
if (!$openocd.Count -or !$scripts.Count) { throw "OpenOCD or st_scripts not found in $CubeIDE" }
$config = Join-Path $PSScriptRoot 'openocd-bluepill.cfg'
Write-Output 'Starting Blue Pill OpenOCD (STLink Negro) on localhost:3333. Stop this console to close the server.'
# OpenOCD writes its normal status messages to stderr, including on success.
$ErrorActionPreference = 'Continue'
& $openocd[-1].FullName -s $scripts[-1].FullName -f $config
exit $LASTEXITCODE
