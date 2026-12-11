# The Key: custom firmware

Custom [QMK](https://qmk.fm) firmware for the Stack Overflow
[The Key](https://stackoverflow.blog/2021/04/01/the-key-copy-paste/) V2, a
three-key macropad made with Drop. It turns The Key into three audio-control
keys that light up while held.

| Key | Sends | Its own LED |
|---|---|---|
| Key 1 (furthest from the USB cable) | Globe (consumer usage `0x29D`) | Red |
| Key 2 | Right Option + M | Green |
| Key 3 (nearest the cable) | Right Option + Comma | Blue |

- The keys act like normal keys: pressing one presses its key or combination, and releasing it releases them.
- The two large LEDs at the ends (the underglow) show the sum of the held keys' colours. Hold all three and they turn white.
- Every LED is off at power-on.
- Lights fade like the Aurora Corne's glow: a 48 ms smoothstep rise, a hold at full while the key is down, and a 1000 ms fade after release. Brightness is the level squared.

## Host control

The computer can hold a key's light through a raw HID report, without sending
any keystroke. A held key lights exactly as a pressed key does, including the
underglow sum. This needs the firmware in this repo and Python's `hid` package.

| Command | What it does |
|---|---|
| `tools/thekey-led hold 1` | Holds key 1 until the CLI releases it |
| `tools/thekey-led hold 1 2 --lock` | Holds keys 1 and 2; only the CLI can release them |
| `tools/thekey-led release 1` | Releases key 1 |
| `tools/thekey-led release all` | Releases all three |

A host hold without `--lock` yields to the key: pressing that key on the board
takes it back, and the light then follows the key. A locked hold ignores the
board, so only `release` or a power cycle clears it.

On Linux, the raw HID interface is root-owned, so install the rule once:

```
sudo cp udev/50-thekey.rules /etc/udev/rules.d/
sudo udevadm control --reload
sudo udevadm trigger --subsystem-match=hidraw
```

The trigger re-applies the rules to nodes that already exist. Unplugging and
replugging The Key does the same.

macOS and Windows need no equivalent: the interface uses a vendor-defined usage
page, so macOS does not treat it as a keyboard and asks for no Input Monitoring
permission, and Windows grants HID access to the user.

Build the CLI with `scripts/build-led`, then run
`tools/thekey-led/target/release/thekey-led`. It finds The Key by vendor
`0x359B`, product `0x000E` and the raw HID usage page, so no address is needed.
With more than one The Key connected, `--path` picks one:

```
thekey-led --path /dev/hidraw1 hold 1
```

The path is the raw HID interface's, as hidapi reports it. A path that is not
the raw HID interface is refused, so a keyboard interface cannot be written to
by mistake.

The report is 32 bytes on usage page `0xFF60`, usage `0x61`, on vendor `0x359B`,
product `0x000E`.

| Byte | Meaning |
|---|---|
| 0 | `1` to hold keys, `2` to clear keys |
| 1 | Keys the CLI holds, or clears: bit 0 is key 1 |
| 2 | Locked keys; a set bit means only the CLI releases it |

A hold adds the keys it names and sets their lock; keys it does not name stay
as they were. A clear releases only the keys it names.

## Why QMK and not RMK

The Key runs on an ATmega32U4, an 8-bit AVR chip. [RMK](https://github.com/rmk-rs/rmk) supports ARM, RISC-V and ESP32 chips only, so this firmware is QMK in C.

## Requirements

- QMK CLI, AVR toolchain and `dfu-programmer`. On Arch Linux:
  `sudo pacman -S qmk dfu-programmer avr-gcc avr-libc avr-binutils`
- A QMK checkout set as `user.qmk_home` (for example with `qmk setup`).
  This firmware was built against QMK commit `261e936c`.
- `rsync`.
- Rust toolchain (`cargo`) for the CLI.

## Commands

| Command | What it does |
|---|---|
| `scripts/test` | Copies the keymap and tests into the QMK checkout, runs the tests in QMK's test harness, runs the CLI's tests, then checks the include rules between the firmware's parts |
| `scripts/build` | Builds `firmware/thekey.hex` |
| `scripts/build-led` | Builds the Rust CLI into `tools/thekey-led/target/release/thekey-led` |
| `scripts/flash` | Flashes `firmware/thekey.hex`, or the `.hex` file given |

## Flashing

1. Put The Key in its bootloader: unplug it, then hold key 1 (or press the S1 button on the board) while plugging it back in. The LEDs stay off.
2. Run `scripts/build`, then `scripts/flash`.

To restore stock behaviour (Ctrl, C, V), run `scripts/flash backup/drop_thekey_v2_default.hex`. The bootloader blocks reading the chip, so the board's original firmware could not be copied. `backup/` holds QMK's stock build instead → [backup/README.md](backup/README.md).

## Layout

| Path | What it holds |
|---|---|
| `keymap/src/glow.c` | The light engine: held keys and the time in, LED colours out. Plain C, no QMK or hardware |
| `keymap/src/thekey.c` | The QMK hooks: sends Globe, feeds key presses and host reports to the engine, and frames to the LEDs |
| `keymap/src/host_hold.c` | Merges the keys the CLI holds with the keys the board holds, and reports the press and release edges |
| `keymap/src/leds.c` | Writes a frame to the five WS2812 LEDs, in their order on the data line |
| `keymap/keymap.c` | The three keys' layout |
| `tests/` | Tests run in QMK's googletest harness, with a fake LED driver, plus the CLI's Python tests |
| `tools/thekey-led/` | The Rust CLI crate that holds and releases keys |
| `udev/50-thekey.rules` | The Linux rule that lets the CLI open the raw HID interface |
| `tools/led-probe/` | Diagnostic firmware that lights each LED position in its own colour |
| `docs/plan.md` | The build plan and the decisions behind it |

## License

MIT → [LICENSE](LICENSE). The files in `backup/` are built from or copied from
QMK and stay under the GPL, version 2 or later → [backup/LICENSE](backup/LICENSE).
