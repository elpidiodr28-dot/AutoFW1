#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT
includes=""
for d in Drivers/common/Inc Drivers/*/Inc; do includes="$includes -I$d"; done
sources="Drivers/uart/Src/uart.c tests/fakes/port_uart_fake.c Drivers/temperatura/Src/temperatura.c tests/fakes/port_temperatura_fake.c Drivers/motor/Src/motor.c Drivers/motor/Src/motor_pot.c Drivers/motor/Src/motor_pwm.c tests/fakes/port_motor_fake.c Drivers/can/Src/can_driver.c tests/fakes/port_can_fake.c"
watchdog_driver=Drivers/watchdog/Src/watchdog.c
watchdog_fake=tests/fakes/port_watchdog_fake.c
watchdog_app="App/Src/app_watchdog.c $watchdog_driver"
sources="$sources Drivers/memoria/Src/memoria.c tests/fakes/port_memoria_fake.c $watchdog_driver $watchdog_fake"
sources="$sources Drivers/rpm/Src/*.c"
# Paths under this project contain no spaces.
gcc -std=c11 -Wall -Wextra -Werror -pedantic $includes tests/test_drivers.c $sources -lm -o "$test_dir/test_drivers"
"$test_dir/test_drivers"
echo 'PASS: validaciones, estados y ports pendientes'

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc tests/test_mediciones.c App/Src/mediciones.c App/Src/mediciones_simuladas.c -o "$test_dir/test_mediciones"
"$test_dir/test_mediciones"
gcc -std=c11 -Wall -Wextra -Werror -pedantic $includes tests/test_uart.c Drivers/uart/Src/uart.c tests/fakes/port_uart_fake.c -o "$test_dir/test_uart"
"$test_dir/test_uart"
for polarity in 0 1; do
    gcc -std=c11 -Wall -Wextra -Werror -pedantic -DTEMPERATURA_NTC_A_GND=$polarity $includes tests/test_temperatura.c Drivers/temperatura/Src/temperatura.c tests/fakes/port_temperatura_fake.c -lm -o "$test_dir/test_temperatura"
    "$test_dir/test_temperatura"
done
gcc -std=c11 -Wall -Wextra -Werror -pedantic $includes tests/test_motor_pot.c Drivers/motor/Src/motor.c Drivers/motor/Src/motor_pot.c Drivers/motor/Src/motor_pwm.c tests/fakes/port_motor_fake.c -o "$test_dir/test_motor_pot"
"$test_dir/test_motor_pot"
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Itests/fakes/adc -ICore/Inc $includes tests/test_board_adc.c Drivers/common/Src/board_adc.c Drivers/temperatura/Src/port_temperatura.c Drivers/motor/Src/port_motor_pot.c -o "$test_dir/test_board_adc"
"$test_dir/test_board_adc"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc tests/test_dtc.c App/Src/dtc.c -o "$test_dir/test_dtc"
"$test_dir/test_dtc"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -Itests/fakes/rtos -ICore/Inc -IApp/Inc $includes -DAUTONODE_TEMP_SIMULADA=1 -DAUTONODE_MOTOR_POT=0 tests/test_app_dtc.c App/Src/dtc.c App/Src/mediciones.c App/Src/isotp_sf.c App/Src/obd.c App/Src/diagnostico.c App/Src/can_tx_job.c App/Src/can_link.c App/Src/comunicaciones.c Drivers/can/Src/can_driver.c tests/fakes/port_can_fake.c App/Src/persistencia.c App/Src/persistencia_store.c Drivers/memoria/Src/memoria.c tests/fakes/port_memoria_fake.c $watchdog_app $watchdog_fake -o "$test_dir/test_app_dtc"
"$test_dir/test_app_dtc"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc $includes tests/test_obd.c App/Src/isotp_sf.c App/Src/obd.c App/Src/diagnostico.c App/Src/dtc.c -o "$test_dir/test_obd"
"$test_dir/test_obd"
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Itests/fakes/can -Itests/fakes/rtos -ICore/Inc $includes tests/test_can_port.c Drivers/can/Src/port_can.c -o "$test_dir/test_can_port"
"$test_dir/test_can_port"
gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc $includes tests/test_can_link.c App/Src/isotp_sf.c App/Src/can_link.c App/Src/can_tx_job.c -o "$test_dir/test_can_link"
"$test_dir/test_can_link"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc  $includes tests/test_persistencia_store.c App/Src/persistencia_store.c Drivers/memoria/Src/memoria.c tests/fakes/port_memoria_fake.c -o "$test_dir/test_persistencia_store"
"$test_dir/test_persistencia_store"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc -Itests/fakes/flash -ICore/Inc $includes tests/test_memoria_port.c Drivers/memoria/Src/port_memoria.c -o "$test_dir/test_memoria_port"
"$test_dir/test_memoria_port"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc -Itests/fakes/rtos -ICore/Inc $includes tests/test_app_clock.c App/Src/app_clock.c -o "$test_dir/test_app_clock"
"$test_dir/test_app_clock"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc -Itests/fakes/rtos -ICore/Inc $includes tests/test_app_watchdog.c $watchdog_app -o "$test_dir/test_app_watchdog"
"$test_dir/test_app_watchdog"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -IApp/Inc -Itests/fakes/rtos -ICore/Inc $includes tests/test_persistencia.c App/Src/persistencia.c App/Src/persistencia_store.c Drivers/memoria/Src/memoria.c tests/fakes/port_memoria_fake.c -o "$test_dir/test_persistencia"
"$test_dir/test_persistencia"
