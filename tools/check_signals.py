"""Capture UART on the bench, or validate an existing nominal capture. No writes."""
import argparse
from pathlib import Path
import time


def fields(line):
    return dict(part.split("=", 1) for part in line.split()[1:] if "=" in part)


def check(lines, min_samples=500, temperature_dc=850, rpm=1000, require_boot=False,
          temperature_source="SIM", temperature_min_dc=None, temperature_max_dc=None,
          motor_pot=False, duty_min=None, duty_max=None):
    samples, health, boots = [], [], 0
    for line in lines:
        line = line.strip()
        if line.startswith("BOOT "):
            boots += 1
        elif line.startswith("DATA "):
            values = fields(line)
            for name in ("N", "MS", "TEMP_DC", "TV", "RPM", "RV"):
                values[name] = int(values[name])
            if temperature_min_dc is None and temperature_max_dc is None:
                assert values["TEMP_DC"] == temperature_dc, "Temperatura inesperada"
            if temperature_min_dc is not None:
                assert values["TEMP_DC"] >= temperature_min_dc, "Temperatura inferior al rango"
            if temperature_max_dc is not None:
                assert values["TEMP_DC"] <= temperature_max_dc, "Temperatura superior al rango"
            assert values["RPM"] == rpm, "RPM inesperadas"
            assert values["TV"] == values["RV"] == 1, "Muestra invalida"
            assert values["TS"] == temperature_source and values["RS"] == "SIM", "Origen incorrecto"
            if temperature_source == "REAL":
                assert int(values["TERR"]) == 0, "Error del sensor"
                assert 4 < int(values["ADC"]) < 4091, "ADC fuera de rango"
                assert 0 <= int(values["MV"]) <= 3300, "Tension fuera de rango"
            if motor_pot:
                assert 0 <= int(values["POT"]) <= 4095, "ADC del potenciometro fuera de rango"
                assert int(values["MERR"]) == int(values["MOUTERR"]) == 0, "Error del control PWM"
                requested, applied, enabled = (int(values[key]) for key in ("PWM_REQ", "PWM", "MEN"))
                assert 0 <= requested <= 1000 and 0 <= applied <= 1000, "PWM fuera de rango"
                assert enabled in (0, 1), "Habilitacion PWM invalida"
                assert applied == (requested if enabled else 0), "PWM incoherente con habilitacion"
                if duty_min is not None:
                    assert applied >= duty_min, "PWM inferior al rango"
                if duty_max is not None:
                    assert applied <= duty_max, "PWM superior al rango"
            if samples:
                assert (values["N"] - samples[-1]["N"]) & 0xffffffff == 1, "Salto de secuencia"
                dt = (values["MS"] - samples[-1]["MS"]) & 0xffffffff
                assert 90 <= dt <= 110, "Intervalo fuera de 100 +/-10 ms: %s" % dt
            samples.append(values)
        elif line.startswith("HEALTH "):
            values = fields(line)
            assert int(values["DROP"]) == 0, "Cola de registro saturada"
            assert int(values["TXERR"]) == 0, "Error UART"
            assert int(values["MISS"]) == 0, "Vencimiento de periodo"
            assert int(values["LATE"]) <= 10, "Retraso mayor a 10 ms"
            assert int(values["HEAP"]) > 0, "Heap agotado"
            assert all(int(n) > 0 for n in values["STK"].split(",")), "Pila sin margen"
            health.append(values)
        elif line:
            raise AssertionError("Linea no reconocida: " + line)
    assert len(samples) >= min_samples, "Muestras insuficientes: %s" % len(samples)
    assert health, "Sin registros HEALTH"
    assert boots <= 1, "Reinicio durante la captura"
    if require_boot:
        assert boots == 1, "Sin mensaje de arranque: abrir captura y reiniciar la placa"
    return len(samples), len(health)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--port", help="Puerto de la Raspberry o adaptador USB-UART")
    source.add_argument("--input", type=Path, help="Validar captura existente")
    parser.add_argument("--output", type=Path, default=Path("capture-signals.log"))
    parser.add_argument("--seconds", type=float, default=60)
    parser.add_argument("--min-samples", type=int, default=500)
    parser.add_argument("--temperature-dc", type=int, default=850)
    parser.add_argument("--temperature-source", choices=("SIM", "REAL"), default="SIM")
    parser.add_argument("--temperature-min-dc", type=int)
    parser.add_argument("--temperature-max-dc", type=int)
    parser.add_argument("--rpm", type=int, default=1000)
    parser.add_argument("--motor-pot", action="store_true", help="Verificar potenciometro y orden PWM; no mide RPM reales")
    parser.add_argument("--duty-min", type=int, help="PWM aplicado minimo, 0..1000")
    parser.add_argument("--duty-max", type=int, help="PWM aplicado maximo, 0..1000")
    parser.add_argument("--require-boot", action="store_true")
    args = parser.parse_args()
    if (args.temperature_min_dc is not None and args.temperature_max_dc is not None
            and args.temperature_min_dc > args.temperature_max_dc):
        parser.error("El minimo de temperatura debe ser menor o igual al maximo")
    if any(value is not None and not 0 <= value <= 1000 for value in (args.duty_min, args.duty_max)):
        parser.error("Los limites de PWM deben estar en 0..1000")
    if args.duty_min is not None and args.duty_max is not None and args.duty_min > args.duty_max:
        parser.error("El minimo de PWM debe ser menor o igual al maximo")
    if not args.motor_pot and (args.duty_min is not None or args.duty_max is not None):
        parser.error("Los limites de PWM requieren --motor-pot")
    if args.port:
        try:
            import serial
        except ImportError:
            parser.error("Para captura instalar pyserial; la validacion offline no lo necesita")
        with serial.Serial(args.port, 115200, timeout=0.25) as uart:
            print("Capturando; reiniciar ahora para incluir BOOT. No cambiar valores durante el ensayo nominal.")
            with args.output.open("w", encoding="utf-8") as capture:
                end = time.monotonic() + args.seconds
                first_line = True
                while time.monotonic() < end:
                    raw = uart.readline()
                    if raw:
                        line = raw.decode("ascii", errors="strict")
                        if first_line and not line.startswith(("BOOT ", "DATA ", "HEALTH ")):
                            first_line = False
                            continue  # Puerto abierto a mitad de una linea.
                        first_line = False
                        capture.write(line)
            lines = args.output.read_text(encoding="utf-8").splitlines()
    else:
        lines = args.input.read_text(encoding="utf-8").splitlines()
    try:
        samples, health = check(lines, args.min_samples, args.temperature_dc, args.rpm, args.require_boot,
                                args.temperature_source, args.temperature_min_dc, args.temperature_max_dc,
                                args.motor_pot, args.duty_min, args.duty_max)
    except (AssertionError, KeyError, ValueError) as error:
        raise SystemExit("FAIL: " + str(error))
    print("PASS: %s muestras y %s registros HEALTH; validar LED por separado" % (samples, health))


if __name__ == "__main__":
    main()
