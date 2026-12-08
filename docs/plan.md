# The Key: custom QMK firmware plan

Build order from Dannel, 2026-12-08. No spec document ("we have everything we
need without having to have the formal documentation").

## Decisions

- Firmware: QMK in C. RMK cannot run on the ATmega32U4 (AVR).
- Board: The Key V2 layout (5 RGB LEDs). Inferred from a photo of the PCB;
  the board's USB ID is a generic QMK Builder one (`feed:6060`), so the first
  flash confirms it.
- Keys are numbered left to right, seen from above with the USB cable on the
  right. Key 1 is the "Stack Overflow" key, furthest from the cable.
- The keys act like normal keys: press sends, release releases. No
  microphone-state syncing.
- Lights follow held keys: fade in on press, fade out on release.
- Back up the current firmware into this repository before the first flash.

## Behavior entries

- behavior: holding key 1 holds the Globe key (consumer usage 0x29D) until release
- behavior: holding key 2 holds Right Option + M until release
- behavior: holding key 3 holds Right Option + Comma until release
- behavior: at power-on every LED is off
- behavior: while key 1 is held its own LED fades in to red, and fades out on release
- behavior: while key 2 is held its own LED fades in to green, and fades out on release
- behavior: while key 3 is held its own LED fades in to blue, and fades out on release
- behavior: the two underglow LEDs show the sum of the held keys' colours, with the same fades

## Phases

- Setup [depends-on: none | parallel-safe: no, needs the board and the user's password | agent-suitable: no | shared-artifacts: backup/**]
  1. Install the AVR toolchain, QMK CLI and dfu-programmer (user runs: needs sudo)
  2. Put The Key in its bootloader (user: hold key 1 while plugging in)
  3. Read the current flash into `backup/` and record its checksum
  4. Read the backup a second time and confirm both reads match
- Walking skeleton [depends-on: Setup | parallel-safe: no, it is the walking skeleton | agent-suitable: no | shared-artifacts: keyboards/**, tests/**]
- Remaining phases are ranked once the skeleton's walk names no stub.

## Definition of Done

- Full test run passes
- Security scan output in the session
- Firmware flashed (after confirmation) and each key checked on the real board
