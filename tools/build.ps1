param(
    [ValidateSet('Hardware', 'Wokwi', 'Mcp2515')][string]$Target = 'Hardware',
    [string]$CubeIDE = $env:STM32CUBEIDE_HOME,
    [switch]$PhysicalInputs
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
if (!$CubeIDE) {
    $installations = @(Get-ChildItem 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/headless-build.bat' -ErrorAction SilentlyContinue)
    if ($installations.Count -eq 0) { throw 'Set STM32CUBEIDE_HOME to the CubeIDE installation directory.' }
    $CubeIDE = $installations[-1].DirectoryName
}
$launcher = Join-Path $CubeIDE 'headless-build.bat'
if (!(Test-Path -LiteralPath $launcher)) { throw "Missing CubeIDE launcher: $launcher" }
[xml]$project = Get-Content (Join-Path $projectRoot '.project')
$projectName = $project.projectDescription.name
# Eclipse rejects importing a project that contains its workspace directory.
$workspaceKey = $projectRoot -replace '[^a-zA-Z0-9]', '_'
$workspace = Join-Path ([IO.Path]::GetTempPath()) "AutoNode-CubeIDE-$workspaceKey"
$eclipseConfiguration = Join-Path $workspace 'eclipse-configuration'
$simulation = if ($Target -eq 'Wokwi') { '1' } else { '0' }
$externalCan = if ($Target -eq 'Mcp2515') { '1' } else { '0' }
$inputDefines = @()
if ($PhysicalInputs) {
    if ($Target -ne 'Mcp2515') { throw 'Use -PhysicalInputs with -Target Mcp2515.' }
    $inputDefines = @('-D', 'AUTONODE_TEMP_SIMULADA=0', '-D', 'AUTONODE_MOTOR_POT=1')
}
$configuration = if ($Target -eq 'Wokwi') { 'Wokwi' } else { 'Debug' }
$plugins = Join-Path $CubeIDE 'plugins'
$make = Get-ChildItem "$plugins/*/tools/bin/make.exe" | Select-Object -Last 1
$gcc = Get-ChildItem "$plugins/*/tools/bin/arm-none-eabi-gcc.exe" | Select-Object -Last 1
$originalPath = $env:Path
Push-Location $projectRoot
try {
    if ($make -and $gcc) { $env:Path = "$($make.DirectoryName);$($gcc.DirectoryName);$originalPath" }
    $elf = Join-Path $projectRoot "$configuration/$projectName.elf"
    $startedAt = [DateTime]::UtcNow
    & $launcher -configuration $eclipseConfiguration -data $workspace -import $projectRoot -D "AUTONODE_WOKWI=$simulation" -D "AUTONODE_CAN_MCP2515=$externalCan" @inputDefines -cleanBuild "$projectName/$configuration"
    if ($LASTEXITCODE -ne 0) { throw "CubeIDE failed: $LASTEXITCODE" }
    $builtElf = Get-Item -LiteralPath $elf -ErrorAction SilentlyContinue
    if (!$builtElf -or $builtElf.LastWriteTimeUtc -lt $startedAt) {
        # CubeIDE can generate the makefiles and exit successfully even when its
        # launcher fails to start make. Build the generated rules directly.
        $rules = Join-Path $projectRoot "$configuration/Drivers/can/Src/subdir.mk"
        if (!$make -or !$gcc -or !(Test-Path -LiteralPath $rules) -or
            !(Select-String -LiteralPath $rules -SimpleMatch "-DAUTONODE_WOKWI=$simulation" -Quiet) -or
            !(Select-String -LiteralPath $rules -SimpleMatch "-DAUTONODE_CAN_MCP2515=$externalCan" -Quiet)) {
            throw "CubeIDE did not generate the build rules for $Target."
        }
        if ($PhysicalInputs) {
            foreach ($define in $inputDefines.Where({ $_ -ne '-D' })) {
                if (!(Select-String -LiteralPath $rules -SimpleMatch "-D$define" -Quiet)) {
                    throw "Missing build setting: $define"
                }
            }
        }
        & $make.FullName -C (Join-Path $projectRoot $configuration) -B -j4 all
        if ($LASTEXITCODE -ne 0) { throw "Make failed: $LASTEXITCODE" }
    }
    if (!(Test-Path -LiteralPath $elf)) { throw "Build produced no ELF: $elf" }
    if ($Target -eq 'Wokwi') {
        New-Item -ItemType Directory -Force 'build/wokwi' | Out-Null
        Copy-Item -LiteralPath $elf -Destination "build/wokwi/$projectName.elf"
    } elseif ($Target -eq 'Mcp2515') {
        $outputDir = if ($PhysicalInputs) { 'build/watchdog-can-sensores' } else { 'build/watchdog-can' }
        New-Item -ItemType Directory -Force $outputDir | Out-Null
        Copy-Item -LiteralPath $elf -Destination "$outputDir/$projectName.elf"
    }
} finally {
    $env:Path = $originalPath
    Pop-Location
}
