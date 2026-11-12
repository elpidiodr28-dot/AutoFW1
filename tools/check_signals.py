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
            if "DTC_STK" in values:
                assert int(values["DTC_STK"]) > 0, "Pila de diagnostico sin margen"
            health.append(values)
        elif line.startswith("PERSIST "):
            values=fields(line)
            for name in ("MS","GEN","REQ","SEQ","SAVED","ERR","REJECT","ACK_WAIT","DUR_MS","STK","STATUS","ORIGIN","STORED","READY"):
                assert 0 <= int(values[name]) <= 0xffffffff, "Campo PERSIST fuera de rango"
            assert int(values["STATUS"]) == 0 and int(values["READY"]) == 1, "Persistencia no disponible"
            assert int(values["ORIGIN"]) in (0,1), "Registro persistente invalido"
            assert int(values["STORED"]) in (0,1), "Estado persistente invalido"
            assert int(values["ERR"]) == int(values["REJECT"]) == 0, "Error de persistencia"
            assert int(values["GEN"]) == 0 or int(values["STK"]) > 0, "Pila persistencia sin margen"
        elif line.startswith("CAN "):
            values=fields(line)
            for name in ("MS","RX","TX","DROP","BAD","BUSY","TIMEOUT","TXERR","RXERR","UNSUP","UNAV","LATE","QDROP","STK","STATUS"):
                assert 0 <= int(values[name]) <= 0xffffffff, "Campo CAN fuera de rango"
            assert int(values["STATUS"]) == 0, "CAN no disponible"
            assert int(values["STK"]) > 0, "Pila CAN sin margen"
            for name in ("DROP","TIMEOUT","TXERR","RXERR","QDROP"):
                assert int(values[name]) == 0, "Error CAN: " + name
        elif line.startswith("CAN_REPLY "):
            values=fields(line)
            assert 0 <= int(values["MS"]) <= 0xffffffff, "Tiempo CAN fuera de rango"
            assert int(values["ID"],16) == 0x7e8 and int(values["DLC"]) == 8, "Formato CAN_REPLY invalido"
            data=bytes.fromhex(values["DATA"])
            assert len(data) == 8 and 1 <= data[0] <= 7, "Single Frame CAN_REPLY invalido"
        elif line.startswith("DTC "):
            values = fields(line)
            assert values["EVENT"] in ("CONFIRMED", "NORMAL", "CLEARED"), "Evento DTC desconocido"
            for name in ("MS", "CHG", "REQ"):
                assert 0 <= int(values[name]) <= 0xffffffff, "Campo DTC fuera de rango"
            for name in ("ACTIVE", "STORED", "PENDING"):
                assert int(values[name]) in (0, 1), "Estado DTC invalido"
            assert int(values["PENDING"]) == 0, "Transicion DTC incoherente"
            if values["EVENT"] == "CONFIRMED":
                assert int(values["ACTIVE"]) == int(values["STORED"]) == 1, "Confirmacion DTC incoherente"
            elif values["EVENT"] == "NORMAL":
                assert int(values["ACTIVE"]) == 0, "Retorno DTC incoherente"
            else:
                assert int(values["STORED"]) == 0, "Borrado DTC incoherente"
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
                        if first_line and not line.startswith(("BOOT ", "DATA ", "HEALTH ", "DTC ", "CAN ", "CAN_REPLY ", "PERSIST ")):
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
