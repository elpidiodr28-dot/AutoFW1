"""Exercise the offline checker with independent synthetic records, not hardware."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("check_signals", Path(__file__).parents[1] / "tools/check_signals.py")
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)


class CaptureTests(unittest.TestCase):
    def test_can_records(self):
        lines = self.capture()
        lines.insert(2,"CAN MS=50 RX=2 TX=1 DROP=0 BAD=0 BUSY=0 TIMEOUT=0 TXERR=0 RXERR=0 UNSUP=0 UNAV=0 LATE=0 QDROP=0 STK=64 STATUS=0")
        lines.insert(3,"CAN_REPLY MS=50 ID=7E8 DLC=8 DATA=0341057D00000000")
        self.assertEqual(checker.check(lines,3,require_boot=True),(3,1))
        for before,after in [("DLC=8","DLC=9"),("DATA=0341057D","DATA=ZZ41057D"),
                             ("QDROP=0","QDROP=1"),("STATUS=0","STATUS=4")]:
            with self.subTest(after=after):
                with self.assertRaises((AssertionError,ValueError)):
                    checker.check([line.replace(before,after) for line in lines],3)

    def test_dtc_events_and_stack(self):
        lines = self.capture()
        lines.insert(2, "DTC MS=50 EVENT=CONFIRMED ACTIVE=1 STORED=1 PENDING=0 CHG=2 REQ=0")
        lines.insert(3, "DTC MS=60 EVENT=NORMAL ACTIVE=0 STORED=1 PENDING=0 CHG=3 REQ=0")
        lines.insert(4, "DTC MS=70 EVENT=CLEARED ACTIVE=0 STORED=0 PENDING=0 CHG=4 REQ=17")
        lines[-1] += " DTC_STK=64"
        self.assertEqual(checker.check(lines, 3, require_boot=True), (3, 1))
        for before, after in [("EVENT=NORMAL", "EVENT=UNKNOWN"),
                              ("STORED=1", "STORED=3"),
                              ("DTC_STK=64", "DTC_STK=0")]:
            with self.subTest(after=after):
                with self.assertRaises(AssertionError):
                    checker.check([line.replace(before, after) for line in lines], 3)

    def capture(self):
        lines = ["BOOT MS=0 AutoNode iniciado"]
        for n, ms in [(1, 0xfffffff0), (2, 84), (3, 184)]:
            lines.append("DATA N=%s MS=%s TEMP_DC=850 TV=1 TS=SIM RPM=1000 RV=1 RS=SIM" % (n, ms))
        lines.append("HEALTH MS=184 DROP=0 TXERR=0 LATE=0 MISS=0 HEAP=900 STK=30,100,60")
        return lines

    def test_persist_records(self):
        lines=self.capture()+[
            "PERSIST MS=0 GEN=0 REQ=0 SEQ=0 SAVED=0 ERR=0 REJECT=0 ACK_WAIT=0 DUR_MS=0 STK=0 STATUS=0 ORIGIN=1 STORED=0 READY=1",
            "PERSIST MS=200 GEN=2 REQ=17 SEQ=2 SAVED=2 ERR=0 REJECT=0 ACK_WAIT=0 DUR_MS=3 STK=80 STATUS=0 ORIGIN=1 STORED=0 READY=1"]
        self.assertEqual(checker.check(lines,3),(3,1))
        for before,after in [("ERR=0","ERR=1"),("STATUS=0","STATUS=4"),("READY=1","READY=0"),("ORIGIN=1","ORIGIN=2"),("STORED=0","STORED=2"),("STK=80","STK=0"),("REJECT=0","REJECT=1")]:
            with self.subTest(after=after):
                with self.assertRaises(AssertionError):checker.check([s.replace(before,after) for s in lines],3)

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
