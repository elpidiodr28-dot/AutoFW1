param(
    [switch]$PullUps,
    [string]$CubeIDE = $env:STM32CUBEIDE_HOME
)
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
if (!$CubeIDE) {
    $launcher = Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/headless-build.bat' -ErrorAction SilentlyContinue |
        Select-Object -Last 1
    if (!$launcher) { throw 'Indicar -CubeIDE con la carpeta de STM32CubeIDE.' }
    $CubeIDE = $launcher.DirectoryName
}
$gcc = Get-ChildItem "$CubeIDE/plugins/*/tools/bin/arm-none-eabi-gcc.exe" -ErrorAction SilentlyContinue |
    Select-Object -Last 1
if (!$gcc) { throw "No se encontró GNU Arm en $CubeIDE." }
$variant = if ($PullUps) { 'pullups' } else { 'adaptador' }
$openDrain = if ($PullUps) { 1 } else { 0 }
$outputDir = Join-Path $project 'build/mcp2515-bank'
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
$elf = Join-Path $outputDir "BluePill-MCP2515-$variant.elf"

$gccArgs = @(
    '-mcpu=cortex-m3', '-mthumb', '-Os', '-g', '-std=c11', '-Wall', '-Wextra', '-Werror',
    '-ffunction-sections', '-fdata-sections', '-DSTM32F103xB', "-DCAN_SPI_OPEN_DRAIN=$openDrain",
    '-IDrivers/CMSIS/Include', '-IDrivers/CMSIS/Device/ST/STM32F1xx/Include',
    'tests/bank/mcp2515_bluepill.c', 'Core/Src/system_stm32f1xx.c', 'Core/Src/syscalls.c', 'Core/Src/sysmem.c',
    'Core/Startup/startup_stm32f103c8tx.s', '-TSTM32F103C8TX_FLASH.ld',
    '--specs=nano.specs', '--specs=nosys.specs', '-Wl,--gc-sections', '-o', $elf
)
Push-Location $project
try {
    & $gcc.FullName @gccArgs
    if ($LASTEXITCODE -ne 0) { throw 'Falló la compilación del banco MCP2515.' }
    & (Join-Path $gcc.DirectoryName 'arm-none-eabi-size.exe') $elf
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo verificar el ELF generado.' }
} finally {
    Pop-Location
}
