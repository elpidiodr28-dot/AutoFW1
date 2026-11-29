param([string]$VcVars = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$testOutput = Join-Path $projectRoot 'build/host-tests'
New-Item -ItemType Directory -Force -Path $testOutput | Out-Null
if (-not (Test-Path -LiteralPath $VcVars)) { throw 'Indicar -VcVars con la ruta a vcvars64.bat de Visual Studio.' }
$includes = '/I"../../App/Inc" /I"../../Drivers/common/Inc"'
foreach ($directory in Get-ChildItem (Join-Path $projectRoot 'Drivers') -Directory) {
    if (Test-Path (Join-Path $directory.FullName 'Inc')) { $includes += ' /I"../../Drivers/' + $directory.Name + '/Inc"' }
}
$watchdogDriver = '../../Drivers/watchdog/Src/watchdog.c'
$watchdogFake = '../../tests/fakes/port_watchdog_fake.c'
$watchdogApp = "../../App/Src/app_watchdog.c $watchdogDriver"
$driverSources = "../../Drivers/uart/Src/uart.c ../../tests/fakes/port_uart_fake.c ../../Drivers/temperatura/Src/temperatura.c ../../tests/fakes/port_temperatura_fake.c ../../tests/fakes/port_motor_fake.c ../../tests/fakes/port_can_fake.c ../../tests/fakes/port_memoria_fake.c $watchdogDriver $watchdogFake"
foreach ($name in @('can', 'rpm', 'motor', 'memoria')) {
    foreach ($source in Get-ChildItem (Join-Path $projectRoot "Drivers/$name/Src") -Filter '*.c') {
        if ($source.Name -in @('port_motor.c', 'port_motor_pot.c', 'port_can.c', 'port_can_mcp2515.c', 'port_memoria.c')) { continue }
        $driverSources += ' "../../Drivers/' + $name + '/Src/' + $source.Name + '"'
    }
}
$testBatch = Join-Path $testOutput 'run.cmd'
@"
@echo off
call "$VcVars" >nul
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_drivers.c $driverSources /Fe:test_drivers.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_drivers.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_mediciones.c ../../App/Src/mediciones.c ../../App/Src/mediciones_simuladas.c /Fe:test_mediciones.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_mediciones.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_uart.c ../../Drivers/uart/Src/uart.c ../../tests/fakes/port_uart_fake.c /Fe:test_uart.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_uart.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_temperatura.c ../../Drivers/temperatura/Src/temperatura.c ../../tests/fakes/port_temperatura_fake.c /Fe:test_temperatura.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_temperatura.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /DTEMPERATURA_NTC_A_GND=0 $includes ../../tests/test_temperatura.c ../../Drivers/temperatura/Src/temperatura.c ../../tests/fakes/port_temperatura_fake.c /Fe:test_temperatura_invertida.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_temperatura_invertida.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_motor_pot.c ../../Drivers/motor/Src/motor.c ../../Drivers/motor/Src/motor_pot.c ../../Drivers/motor/Src/motor_pwm.c ../../tests/fakes/port_motor_fake.c /Fe:test_motor_pot.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_motor_pot.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/adc" /I"../../Core/Inc" $includes ../../tests/test_board_adc.c ../../Drivers/common/Src/board_adc.c ../../Drivers/temperatura/Src/port_temperatura.c ../../Drivers/motor/Src/port_motor_pot.c /Fe:test_board_adc.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_board_adc.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_dtc.c ../../App/Src/dtc.c /Fe:test_dtc.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_dtc.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/rtos" /I"../../Core/Inc" $includes /DAUTONODE_TEMP_SIMULADA=1 /DAUTONODE_MOTOR_POT=0 ../../tests/test_app_dtc.c ../../App/Src/dtc.c ../../App/Src/mediciones.c ../../App/Src/isotp_sf.c ../../App/Src/obd.c ../../App/Src/diagnostico.c ../../App/Src/can_tx_job.c ../../App/Src/can_link.c ../../App/Src/comunicaciones.c ../../Drivers/can/Src/can_driver.c ../../tests/fakes/port_can_fake.c ../../App/Src/persistencia.c ../../App/Src/persistencia_store.c ../../Drivers/memoria/Src/memoria.c ../../tests/fakes/port_memoria_fake.c $watchdogApp $watchdogFake /Fe:test_app_dtc.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_app_dtc.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_obd.c ../../App/Src/isotp_sf.c ../../App/Src/obd.c ../../App/Src/diagnostico.c ../../App/Src/dtc.c /Fe:test_obd.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_obd.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/can" /I"../../tests/fakes/rtos" /I"../../Core/Inc" $includes ../../tests/test_can_port.c ../../Drivers/can/Src/port_can.c /Fe:test_can_port.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_can_port.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC $includes ../../tests/test_can_link.c ../../App/Src/isotp_sf.c ../../App/Src/can_link.c ../../App/Src/can_tx_job.c /Fe:test_can_link.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_can_link.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC  $includes ../../tests/test_persistencia_store.c ../../App/Src/persistencia_store.c ../../Drivers/memoria/Src/memoria.c ../../tests/fakes/port_memoria_fake.c /Fe:test_persistencia_store.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_persistencia_store.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/flash" /I"../../Core/Inc" $includes ../../tests/test_memoria_port.c ../../Drivers/memoria/Src/port_memoria.c /Fe:test_memoria_port.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_memoria_port.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/rtos" /I"../../Core/Inc" $includes ../../tests/test_app_clock.c ../../App/Src/app_clock.c /Fe:test_app_clock.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_app_clock.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/rtos" /I"../../Core/Inc" $includes ../../tests/test_app_watchdog.c $watchdogApp /Fe:test_app_watchdog.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_app_watchdog.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
cl /nologo /W4 /WX /std:c11 /TC /I"../../tests/fakes/rtos" /I"../../Core/Inc" $includes ../../tests/test_persistencia.c ../../App/Src/persistencia.c ../../App/Src/persistencia_store.c ../../Drivers/memoria/Src/memoria.c ../../tests/fakes/port_memoria_fake.c /Fe:test_persistencia.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
test_persistencia.exe
if not "%errorlevel%"=="0" exit /b %errorlevel%
exit /b %errorlevel%
"@ | Set-Content -LiteralPath $testBatch -Encoding ASCII
Push-Location $testOutput
try {
    & cmd.exe /d /c $testBatch
    if ($LASTEXITCODE -ne 0) { throw "Pruebas fallidas: $LASTEXITCODE" }
} finally { Pop-Location }
