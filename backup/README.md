# Stock firmware for The Key

These files restore The Key's stock behaviour. They are **not** a copy of the
firmware the board shipped with.

## Why there is no exact copy

On 2026-12-08 the board was put in its bootloader (Atmel DFU, `03eb:2ff4`)
and read with `dfu-programmer atmega32u4 read` and `read --eeprom`. Both were
refused (`Memory read error`; the debug log shows `LIBUSB_ERROR_PIPE` on the
read command at address 0). The bootloader blocks reads until a full chip
erase, so the original firmware could not be copied over USB.

Before that flash, the board reported USB ID `feed:6060`, manufacturer
"qmkbuilder": a build from the Keyboard Firmware Builder (kbfirmware.com),
not this QMK build.

## Files

| File | What it is |
|---|---|
| `drop_thekey_v2_default.hex` | QMK `drop/thekey/v2`, keymap `default`: Left Ctrl, C, V |
| `drop_thekey_v2_default-macos.hex` | QMK `drop/thekey/v2`, keymap `default-macos`: Left Cmd, C, V |
| `qmk-keyboard.json` | The QMK board definition both were built from |

Built from qmk_firmware commit `261e936c14c7b732a2fd6c9bd2a5ac4f405a987f`
(2026-11-26) with `qmk compile -kb drop/thekey/v2 -km default` (and
`-km default-macos`).

| File | SHA-256 |
|---|---|
| `drop_thekey_v2_default.hex` | `c280f9275ad78ff8da81bb8b3c8145d00b045cd4f010a91407480175c48c96c4` |
| `drop_thekey_v2_default-macos.hex` | `19ff8922e4fa3b2c4b43f45e76f028c0f1c3b7eb30cc1bf4e25e328b6f1c2914` |

## Restoring

1. Unplug The Key. Press the S1 button on the board (or hold the key furthest
   from the USB cable) while plugging it in.
2. Flash:

   ```
   dfu-programmer atmega32u4 erase --force
   dfu-programmer atmega32u4 flash drop_thekey_v2_default.hex
   dfu-programmer atmega32u4 reset
   ```
