"""Exercise the offline checker with independent synthetic records, not hardware."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("check_signals", Path(__file__).parents[1] / "tools/check_signals.py")
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)


class CaptureTests(unittest.TestCase):
    def capture(self):
        lines = ["BOOT MS=0 AutoNode iniciado"]
        for n, ms in [(1, 0xfffffff0), (2, 84), (3, 184)]:
            lines.append("DATA N=%s MS=%s TEMP_DC=850 TV=1 TS=SIM RPM=1000 RV=1 RS=SIM" % (n, ms))
        lines.append("HEALTH MS=184 DROP=0 TXERR=0 LATE=0 MISS=0 HEAP=900 STK=30,100,60")
        return lines

    def test_normal_and_wrap(self):
        self.assertEqual(checker.check(self.capture(), 3, require_boot=True), (3, 1))

    def test_gap_and_invalid(self):
        for before, after in [("N=2", "N=4"), ("TV=1", "TV=0"), ("DROP=0", "DROP=1"),
                              ("LATE=0", "LATE=11"), ("TS=SIM", "TS=REAL"),
                              ("MS=184", "MS=250")]:
            with self.subTest(after=after):
                lines = [line.replace(before, after) for line in self.capture()]
                with self.assertRaises(AssertionError):
                    checker.check(lines, 3)

    def test_real_sensor_range(self):
        lines = [line.replace("TEMP_DC=850", "TEMP_DC=250").replace("TS=SIM", "TS=REAL")
                 + (" ADC=2048 MV=1650 TERR=0" if line.startswith("DATA ") else "")
                 for line in self.capture()]
        self.assertEqual(checker.check(lines, 3, temperature_source="REAL",
                                      temperature_min_dc=230, temperature_max_dc=270), (3, 1))
        for before, after in [("ADC=2048", "ADC=4095"), ("TERR=0", "TERR=4"),
                              ("TEMP_DC=250", "TEMP_DC=280"), ("TV=1", "TV=0")]:
            with self.subTest(after=after):
                with self.assertRaises(AssertionError):
                    checker.check([line.replace(before, after) for line in lines], 3,
                                  temperature_source="REAL", temperature_min_dc=230,
                                  temperature_max_dc=270)

    def test_pot_motor(self):
        lines = [line +
                 (" POT=2048 PWM_REQ=500 PWM=500 MEN=1 MERR=0 MOUTERR=0" if line.startswith("DATA ") else "")
                 for line in self.capture()]
        self.assertEqual(checker.check(lines, 3, motor_pot=True, duty_min=450, duty_max=550), (3, 1))
        for before, after in [("POT=2048", "POT=65535"), ("MERR=0", "MERR=5"),
                              ("MOUTERR=0", "MOUTERR=4"), ("PWM=500", "PWM=1000"),
                              ("MEN=1", "MEN=0")]:
            with self.subTest(after=after):
                with self.assertRaises(AssertionError):
                    checker.check([line.replace(before, after) for line in lines], 3,
                                  motor_pot=True, duty_min=450, duty_max=550)

    def test_pot_stopped(self):
        lines = [line +
                 (" POT=2048 PWM_REQ=500 PWM=0 MEN=0 MERR=0 MOUTERR=0" if line.startswith("DATA ") else "")
                 for line in self.capture()]
        self.assertEqual(checker.check(lines, 3, motor_pot=True, duty_min=0, duty_max=0), (3, 1))


if __name__ == "__main__":
    unittest.main()
