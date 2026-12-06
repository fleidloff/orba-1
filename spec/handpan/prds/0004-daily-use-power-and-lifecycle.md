# PRD 0004: Daily use: power and lifecycle

- Status: done, checked by Frederik on the Orba
- Owner: Frederik
- Changes: the test image `play` of PRD 0003 becomes the firmware for daily use (`orba`, built from `play.c`)
- Touches: `firmware/handpan/play.c`, `firmware/shared/daily.c` (new), `firmware/shared/board.c`, `firmware/handpan/controls.c`,
  `firmware/shared/leds.c`, `firmware/handpan/Makefile`, `tools/test_daily.c` (new), `tools/read_status.py`,
  `spec/handpan/docs/architecture.md`, [ADR 0008](../adrs/0008-crash-recovery-with-watchdog-and-reset.md)

## Problem

PRD 0003 makes the Orba a handpan, but `play` is still a test image:

- It ends after 10 minutes, or when Vol+ and Vol− are held 2 s, and jumps into DFU mode.
- At power-on the Orba starts our image, but nothing guarantees a clean start for daily use.
- The power button cuts the power in hardware. The firmware gets no chance to save or fade out.
- No auto-off when the Orba lies unused on battery.
- No battery feedback: no warning before the cut at 3.695 V, no charging light, no way to see the charge level.
- Unknown: does the battery charge while the Orba is off on USB (PRD 0002, open)?
- No temperature input (stock 0.15.13 has none that works; accepted in
  [ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md)).
- The way to install a new firmware (Vol+ at power-on, ROM DFU) works, but no requirement keeps it.
- A crash ends in DFU mode: every fault and unexpected interrupt goes to `irq_default`, which jumps into DFU (right
  for test images, which read the status block afterwards). In daily use the Orba then stays silent until it is
  turned off and on, and DFU runs with the charger off, so the battery drains even on USB. A hang (a loop that never
  ends) is not caught at all.

What already works (PRD 0003, F13): `power_task` once a second, charging on USB with the stock rule, off below
3.695 V.

## Goal

1. The Orba runs our firmware all day like a finished instrument: it starts, plays until you turn it off, and keeps
   the battery safe. After a crash or a hang it starts again by itself.
2. You always know when the battery is low or charging.
3. A new firmware can always be installed.

## Users

| User | Wants |
| --- | --- |
| Frederik | an Orba he picks up and plays, and charges like any device |

## User stories

1. I press power. The Orba starts and plays. It does not stop by itself while I play.
2. I put the Orba down and forget it. On battery it turns itself off after a while.
3. The battery runs low. The Orba warns me before it turns off.
4. I plug in USB. A light shows that it charges, and when it is full.
5. I want to see the charge level. A gesture shows it on the LEDs.
6. I turn the Orba off. My settings are kept, and it does not click.
7. I want a new firmware. Vol+ at power-on still gives DFU.
8. The firmware crashes or hangs. The Orba restarts within a few seconds and I play on, with my settings.

## Scope

### In scope

- The image lifecycle: no timeout, no jump into DFU in normal use.
- Turning off, auto-off, low-battery warning, charging display, charge level display.
- Charging while off: measure it, then decide.
- The update path (ROM DFU) as a requirement.
- Crash recovery: a watchdog for hangs, a restart into our image after a fault.

### Out of scope

- A temperature input (no working sensor known; revisit if one is found).
- Bluetooth, USB MIDI.
- New sounds or controls.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The daily image runs until it is turned off. It never enters DFU by itself. A test build may keep the timeout and the status block. |
| F2 | Power-on starts the daily image. Vol+ held at power-on still enters the ROM DFU (the way to every new firmware and back to stock). |
| F3 | Turning off: the settings are saved, the audio fades out, the LEDs turn off, then `power_off`. The power button (PB8), held 30 ms after its first release, starts it. Whether the hardware cuts the power first is measured in M1. |
| F4 | Auto-off on battery after 10 minutes without a touch or a button (Frederik), with the same clean turn-off as F3. The last 10 s fade the sound and the lights; a touch or a button cancels. On USB no auto-off; after the unplug the 10 minutes start again. |
| F5 | Low battery: below 3.75 V on battery (3 readings in a row), pad 8's LED stays dim red, also while playing (Frederik), until above 3.80 V or USB. An empty battery at power-on: pad 8 blinks red for 3 s, then off. |
| F6 | Charging: shown only with the gesture of F7 (Frederik, after test 1: not at the start, not at a plug-in). The colors and the charging pulse: [PRD 0012](0012-battery-gauge-colors.md) (was: amber while charging, green when full). |
| F7 | Vol+ and Vol− pressed together (without "A") show the charge level for 2 s: 1 to 8 LEDs from 3.695 V to 4.12 V, in the colors of [PRD 0012](0012-battery-gauge-colors.md) (was: white on battery, red when low). When the second button comes within 300 ms of the first, the volume stays as it was. |
| F8 | Charging while off: measured. If the Orba does not charge when off, the PRD says so and the user is told (the charging light only while on). |
| F9 | The battery rules of PRD 0002 and ADR 0005 stay: the charger is off unless `power_task` runs the stock rule. |
| F11 | Crash recovery: a fault or an unexpected interrupt restarts into the daily image, not into DFU; the independent watchdog (IWDG, 2 s, at least 1.4 s) restarts a hung firmware. The status block keeps `restarts`, `crash` (fault or hang) and `fault_pc` over the reset. A test build keeps the jump into DFU. After 3 restarts in a row (each before the image ran 60 s) the Orba blinks magenta for 5 s and stays off. [ADR 0008](../adrs/0008-crash-recovery-with-watchdog-and-reset.md) |
| F10 | All power logic that can be portable has a host check that fails when the logic breaks. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | Measure: charging while off on USB; how the power button looks to the firmware (a pin, a line before the cut?) | the facts in hardware.md |
| M2 | The daily image (F1, F2) | it plays longer than 10 minutes; Vol+ at power-on still gives DFU |
| M3 | Turn-off and auto-off (F3, F4) | settings survive; no click; auto-off on battery |
| M4 | Battery feedback (F5, F6, F7) | by hand, on battery and on USB |
| M4b | Crash recovery (F11) | a test build that faults on purpose and one that hangs both restart into the image; the status block shows the fault and the count; 3 crashes in a row stay off with the error light |
| M5 | Frederik checks it | by hand, a day of normal use |

## Decision records

Taken with Frederik:

- **A separate PRD for daily use, not a milestone in PRD 0003.** PRD 0003 is the instrument; this one makes it a
  device you can live with.
- **Crash recovery belongs here (F11)** (Frederik, after PRD 0003 M7): a crash must never leave the Orba silent in
  DFU with the charger off.
- **The volume is not saved; it starts at 40** (Frederik, after PRD 0003 M7): headphones never start too loud.
  Superseded by PRD 0003 M10 (Frederik): the volume is saved and comes back at 60 % at most.

Taken with Frederik (before the build):

- **Charge level:** Vol+ and Vol− together. The test build still ends with both held 2 s.
- **Charging light:** only with the gesture, never while playing. (First: also at a plug-in; changed after test 1,
  because USB at power-on showed the gauge at every start.)
- **The start (after test 1):** the pads light up one by one in the zig-zag, from the lowest note (pad 4) to the
  highest (pad 8), 90 ms apart, in the purple of a played note.
- **Low battery:** pad 8's LED dim red, always on below 3.75 V.
- **Auto-off:** 10 minutes, as stock 0.15.13.

Taken by Claude, for Frederik's review:

- **The daily image is `play.c` built with `DAILY`** (`orba`, image 40), not a second source file. `play` (30) stays the
  test build with the timeout, the status block readback and the jump into DFU. `orba_fault` (41) and `orba_hang`
  (42) are the crash tests of M4b.
- **The power button turns off on a press** (30 ms, after the first release), not on a long hold as stock: the
  firmware may get only a short time before the hardware cuts (M1 measures it). The settings are also saved 5 s
  after each change (PRD 0003 F9), so a hard cut loses at most the last 5 s.
- **The turn-off fade is 0.3 s** (sound and LEDs), then the save, then `power_off`.
- **The auto-off warns with a 10 s fade** of the sound and the lights; a touch cancels it (stock cancels with the
  power button).
- **The crash recovery** in [ADR 0008](../adrs/0008-crash-recovery-with-watchdog-and-reset.md) (proposed): IWDG 2 s,
  a reset on a fault, the error light magenta, "3 in a row" counted as 3 restarts that each came before 60 s of
  running.
- **The volume buttons both down no longer skip `controls_buttons`**: the gesture lives in `controls.c`, where the
  host check covers it.

## Open questions

1. Answered (test 1): the firmware sees the power button press before the hardware cuts the power; F3 stays.
2. Does the battery charge while the Orba is off on USB (M1, test 2)? Answered in daily use: yes
   (Frederik).
3. A restart on battery: after a reset PB15 floats until `board_init` drives it high (now the first thing it does).
   Does the Orba stay on (test 4)?
4. A crash while Vol+ is held: a reset then samples BOOT0 low and starts the ROM DFU (the charger off). Rare; not
   handled.

Answered: the auto-off time (10 minutes), the charge level gesture (Vol+ and Vol−), the colors (F5 to
F7), the watchdog timeout and the restart rule (F11, ADR 0008). The IWDG cannot be stopped: only the daily builds
start it, after all of the init, and the crash tests enter DFU before they start it.

## Continue here

Built on `feat/prd-0004-daily-use`: F1 to F7, F9 to F11 in the firmware; F10 checked on the Mac
(`tools/test_daily.c`: the power button, the auto-off and its fade, the low-battery LED, the gauge;
`tools/test_controls.c`: the gesture). The daily image `orba` is 38.3 KB of 48 KB.
Test 1 done (the power button fades and saves). Next, over the next days (Frederik): tests 2 to 6.
Then Frederik reviews ADR 0008 and the decisions "taken by Claude", and the PRD is closed.

## Test session

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/<image>.bin` (Vol+ held at power-on for DFU). `orba` does
not end in DFU: to read the status block of a crash test, it enters DFU by itself after the third crash. Flash `orba`
back at the end ([hardware.md, Development loop](../../hardware/hardware.md#development-loop)).

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `orba` | M1, M2, M3 | On USB, then on battery. Play 1 minute. Change a setting (for example the scale), wait 1 s, press the power button. Then power on again. Vol+ at power-on gives DFU | Does the sound and the light fade for 0.3 s (the firmware saw the button), or go dark at once (the hardware cut)? Is the new setting back after the power-on (saved at the turn-off)? A click? **Done:** the fade came, the setting was back (Frederik: "yes"). After it: the gauge only on the gesture, the zig-zag start lights |
| 2 | `play` | M1 (F8) | On USB, battery below 3.92 V: play 1 minute, end with Vol+ and Vol− held 2 s, read the status (`debug[32]` = battery mV at the start, before the charger runs). Then power off on USB for 2 hours, power on, end, read again | `debug[32]` before and after: up = it charges while off |
| 3 | `orba` | M3, M4 | On battery: Vol+ and Vol− (the gauge); plug in USB, Vol+ and Vol− again (amber or green), unplug. Put the Orba down for 10 minutes; touch once in the last 10 s, then leave it | The gauge in white, then amber or green; the fade cancels on a touch; off 10 minutes later |
| 4 | `orba_fault` | M4b | On battery. Play; it faults 20 s after each start | It restarts twice and plays on; the third time it blinks magenta 5 s and enters DFU (the LEDs off). Status: `restarts` 3, `crash` fault, `fault_pc` in `main`. Does it stay on at each restart on battery (open question 3)? |
| 5 | `orba_hang` | M4b | On USB. Play; it hangs 20 s after each start | The sound stops within about 2 s, then it restarts; the third time magenta, DFU. Status: `restarts` 3, `crash` hang |
| 6 | `orba` | M5 | A day of normal use | Frederik |
