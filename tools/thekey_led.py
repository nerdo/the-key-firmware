"""Sends hold and release reports to The Key's raw HID interface."""

import argparse
import sys

REPORT_LEN = 32
OP_SET = 1
OP_CLEAR = 2
KEY_COUNT = 3
ALL_KEYS = (1 << KEY_COUNT) - 1

VID = 0x359B
PID = 0x000E
RAW_USAGE_PAGE = 0xFF60
RAW_USAGE = 0x61


def build_report(opcode, mask, lock_mask=0):
    report = bytearray(REPORT_LEN)
    report[0] = opcode
    report[1] = mask
    report[2] = lock_mask
    return bytes(report)


def parse_keys(values):
    mask = 0
    for value in values:
        key = int(value)
        if key < 1 or key > KEY_COUNT:
            raise ValueError(f"key {value} is not 1, 2 or 3")
        mask |= 1 << (key - 1)
    return mask


def find_path(hid_module):
    for device in hid_module.enumerate(VID, PID):
        if device.get("usage_page") == RAW_USAGE_PAGE and device.get("usage") == RAW_USAGE:
            return device["path"]
    return None


def send_report(report, hid_module=None):
    if hid_module is None:
        import hid as hid_module

    path = find_path(hid_module)
    if path is None:
        raise RuntimeError("The Key's raw HID interface was not found")

    device = hid_module.Device(path=path)
    try:
        device.write(report)
    finally:
        device.close()


def main(argv=None, send=None):
    if send is None:
        send = send_report

    parser = argparse.ArgumentParser(prog="thekey-led", description="Holds The Key's lights from the computer.")
    commands = parser.add_subparsers(dest="command", required=True)

    hold = commands.add_parser("hold", help="hold keys until the CLI releases them")
    hold.add_argument("keys", nargs="+", help="1, 2 or 3")
    hold.add_argument("--lock", action="store_true", help="only the CLI can release the keys")

    release = commands.add_parser("release", help="release keys")
    release.add_argument("keys", nargs="+", help="1, 2, 3 or all")

    args = parser.parse_args(argv)

    try:
        if args.command == "hold":
            mask = parse_keys(args.keys)
            send(build_report(OP_SET, mask, mask if args.lock else 0))
        else:
            mask = ALL_KEYS if args.keys == ["all"] else parse_keys(args.keys)
            send(build_report(OP_CLEAR, mask))
    except ValueError as error:
        print(error, file=sys.stderr)
        return 2
    except RuntimeError as error:
        print(error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
