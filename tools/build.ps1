param(
    [ValidateSet('Hardware', 'Wokwi')][string]$Target = 'Hardware',
    [string]$CubeIDE = $env:STM32CUBEIDE_HOME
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
$simulation = if ($Target -eq 'Wokwi') { '1' } else { '0' }
$configuration = if ($Target -eq 'Wokwi') { 'Wokwi' } else { 'Debug' }
Push-Location $projectRoot
try {
    & $launcher -data $workspace -import $projectRoot -D "AUTONODE_WOKWI=$simulation" -cleanBuild "$projectName/$configuration"
    if ($LASTEXITCODE -ne 0) { throw "CubeIDE failed: $LASTEXITCODE" }
    $elf = Join-Path $projectRoot "$configuration/$projectName.elf"
    if (!(Test-Path -LiteralPath $elf)) { throw "Build produced no ELF: $elf" }
    if ($Target -eq 'Wokwi') {
        New-Item -ItemType Directory -Force 'build/wokwi' | Out-Null
        Copy-Item -LiteralPath $elf -Destination "build/wokwi/$projectName.elf"
    }
} finally { Pop-Location }
