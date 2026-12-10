"""The CLI's report building and argument handling, without the device."""

import subprocess
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))

import thekey_led


class BuildReport(unittest.TestCase):
    def test_a_hold_report_carries_the_opcode_the_keys_and_the_locks(self):
        report = thekey_led.build_report(thekey_led.OP_SET, 0x01, 0x01)
        self.assertEqual(len(report), 32)
        self.assertEqual(list(report[:4]), [1, 1, 1, 0])


class ParseKeys(unittest.TestCase):
    def test_keys_1_and_2_become_the_first_two_bits(self):
        self.assertEqual(thekey_led.parse_keys(["1", "2"]), 0x03)


class Main(unittest.TestCase):
    def test_hold_1_with_lock_sends_a_locked_hold_report(self):
        sent = []
        thekey_led.main(["hold", "1", "--lock"], send=sent.append)
        self.assertEqual(len(sent), 1)
        self.assertEqual(list(sent[0][:3]), [1, 1, 1])


    def test_release_1_sends_a_clear_report(self):
        sent = []
        thekey_led.main(["release", "1"], send=sent.append)
        self.assertEqual(len(sent), 1)
        self.assertEqual(list(sent[0][:3]), [2, 1, 0])


class FindPath(unittest.TestCase):
    def test_the_raw_hid_interface_is_chosen(self):
        class FakeHid:
            @staticmethod
            def enumerate(vid, pid):
                return [
                    {"path": b"/dev/hidraw0", "usage_page": 0x0001, "usage": 0x06},
                    {"path": b"/dev/hidraw3", "usage_page": 0xFF60, "usage": 0x61},
                ]

        self.assertEqual(thekey_led.find_path(FakeHid), b"/dev/hidraw3")


class InvalidKey(unittest.TestCase):
    def test_hold_4_exits_2_and_names_the_key(self):
        tool = Path(__file__).resolve().parent.parent / "tools" / "thekey_led.py"
        result = subprocess.run([sys.executable, str(tool), "hold", "4"], capture_output=True, text=True)
        self.assertEqual(result.returncode, 2)
        self.assertIn("key 4 is not 1, 2 or 3", result.stderr)


class NoDevice(unittest.TestCase):
    def test_hold_1_without_the_device_exits_1_without_a_traceback(self):
        tool = Path(__file__).resolve().parent.parent / "tools" / "thekey-led"
        result = subprocess.run([sys.executable, str(tool), "hold", "1"], capture_output=True, text=True)
        self.assertEqual(result.returncode, 1)
        self.assertIn("raw HID interface was not found", result.stderr)
        self.assertNotIn("Traceback", result.stderr)


if __name__ == "__main__":
    unittest.main()
