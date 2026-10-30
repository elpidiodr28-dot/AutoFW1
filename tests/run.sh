#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT
includes=""
for d in Drivers/common/Inc Drivers/*/Inc; do includes="$includes -I$d"; done
sources="Drivers/uart/Src/uart.c tests/fakes/port_uart_fake.c Drivers/temperatura/Src/temperatura.c tests/fakes/port_temperatura_fake.c Drivers/motor/Src/motor.c Drivers/motor/Src/motor_pot.c Drivers/motor/Src/motor_pwm.c tests/fakes/port_motor_fake.c"
for d in can rpm memoria watchdog; do sources="$sources Drivers/$d/Src/*.c"; done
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
