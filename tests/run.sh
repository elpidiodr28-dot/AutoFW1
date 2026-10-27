#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT
includes=""
for d in Drivers/common/Inc Drivers/*/Inc; do includes="$includes -I$d"; done
sources=""
for d in uart can temperatura rpm motor memoria watchdog; do sources="$sources Drivers/$d/Src/*.c"; done
# Paths under this project contain no spaces.
gcc -std=c11 -Wall -Wextra -Werror -pedantic $includes tests/test_drivers.c $sources -o "$test_dir/test_drivers"
"$test_dir/test_drivers"
echo 'PASS: validaciones, estados y ports pendientes'
