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
- behavior: a fade in takes 48 ms and a fade out 1000 ms, on the Aurora Corne curves
- behavior: each role (key 1-3 LED, underglow) drives the physical LED in that place (needs a probe flash to map)

## Phases

- Setup [depends-on: none | parallel-safe: no, needs the board and the user's password | agent-suitable: no | shared-artifacts: backup/**]
  1. Install the AVR toolchain, QMK CLI and dfu-programmer (user runs: needs sudo)
  2. Put The Key in its bootloader (user: hold key 1 while plugging in)
  3. Read the current flash into `backup/` and record its checksum
  4. Read the backup a second time and confirm both reads match
- Walking skeleton [depends-on: Setup | parallel-safe: no, it is the walking skeleton | agent-suitable: no | shared-artifacts: keyboards/**, tests/**]

  Parts of the request:
  - key 1 sends Globe
  - key 2 sends Right Option + M
  - key 3 sends Right Option + Comma
  - releasing a key releases what it sent
  - all LEDs off at power-on
  - each key's own LED glows its colour (red, green, blue) while held
  - the two underglow LEDs show the sum of the held keys' colours
  - lights fade in on press and fade out on release

  Seams on the thread, outermost first:
  1. thekey: the firmware's QMK hooks. Key events in, LED frames out, and
     the composition root. `keymap/src/thekey.c`
  2. glow: the light engine. Held keys and the time in, five colours out.
     `keymap/src/glow.c`
  3. leds: writes a frame of five colours to the LED driver. `keymap/src/leds.c`

  Tasks:
  1. [done] Write the skeleton assertion (`tests/test_skeleton.cpp`)
  2. [done] Name the seams (this list)
  3. [done] Scaffold one stub per seam
  4. [done] Declare the include rules between seams; break one deliberately
  5. [done] Forecast the chain, run, compare
  6. [done] Replace glow (innermost), re-walk
  7. [done] Replace leds, re-walk
  8. [done] Replace thekey, re-walk

  Skeleton sentence (agreed 2026-12-08):
  "Starting with every LED off, holding key 1, then key 2, then key 3 sends
  Globe, Right Option + M and Right Option + Comma, fades each key's own LED
  up to red, green and blue and the two underglow LEDs up to white; releasing
  all three releases every key and fades every LED back to off."
- Re-walk after the crossing [depends-on: Walking skeleton | parallel-safe: no, it is the skeleton | agent-suitable: no | shared-artifacts: none]
  1. [done] Walk names no stub; journey still fails on the sentence
- Light engine [depends-on: Walking skeleton | parallel-safe: no, one working copy | agent-suitable: no | shared-artifacts: keymap/src/glow.*, tests/test_glow.cpp]
  Fade rule (Dannel, 2026-12-08: "use what we have in Aurora Corne"): the
  level rises over 48 ms on a smoothstep curve, holds at full while the key
  is held, and fades over 1000 ms as (1 - t/1000)^2, starting at the release
  or at the peak if that comes later; brightness is 255 * level^2. A key
  pressed again mid-fade rises from the level it had.
  1. [done] test: with no key pressed, every light is off
  2. [done] impl: with no key pressed, every light is off
  3. [done] test: a key held past its fade-in shows its own colour at full brightness
  4. [done] impl: a key held past its fade-in shows its own colour at full brightness
  5. [done] test: halfway through the fade-in a key's light is at level 0x7F
  6. [done] impl: halfway through the fade-in a key's light is at level 0x7F
  7. [done] test: halfway through the fade-out from full, a key's light is at level 0x80
  8. [done] impl: halfway through the fade-out from full, a key's light is at level 0x80
  9. [done] test: a key released mid-fade-in fades out from the level it reached
  10. [done] impl: a key released mid-fade-in fades out from the level it reached
  11. [done] test: a key pressed again mid-fade-out rises from the level it had
  12. [done] impl: a key pressed again mid-fade-out rises from the level it had
  13. [done] test: a key held for 5 hours still shows full brightness
  14. [done] impl: a key held for 5 hours still shows full brightness
  15. [done] test: the underglow shows the sum of the held keys' colours
  16. [done] impl: the underglow shows the sum of the held keys' colours
  17. [done] Re-walk the skeleton
- Keys and power-on [depends-on: Light engine | parallel-safe: no, one working copy | agent-suitable: no | shared-artifacts: keymap/src/thekey.*, tests/test_thekey.cpp]
  1. [done] test: at power-on every LED shows off
  2. [done] impl: at power-on every LED shows off
  3. [done] test: holding key 1 holds Globe until it is released
  4. [done] impl: holding key 1 holds Globe until it is released
  5. [done] test: holding key 2 holds Right Option + M until it is released
  6. [done] impl: holding key 2 holds Right Option + M until it is released
  7. [done] test: holding key 3 holds Right Option + Comma until it is released
  8. [done] impl: holding key 3 holds Right Option + Comma until it is released
  9. [done] Re-walk the skeleton; remove its expected-to-fail wrapper when it passes
- LED placement [depends-on: Keys and power-on | parallel-safe: no, needs the board | agent-suitable: no | shared-artifacts: keymap/src/leds.h]
  1. [done] Probe the LED positions (tools/led-probe) and set them in keymap/src/leds.h

## Definition of Done

- [done] Full test run passes (14 tests)
- [done] Security scan output in the session (flawfinder, gitleaks)
- [done] Firmware flashed and checked on the real board ("it works beautifully", 2026-12-08)
- [done] No expected-to-fail marker left in the suite
- [done] Firmware build passes (`qmk compile`)
