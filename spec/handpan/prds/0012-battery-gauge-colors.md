# PRD 0012: Battery gauge colors

- Status: done, checked by Frederik on the Orba (green at 4 of 8 LEDs, the pulse on USB; yellow and red
  not seen), on `feat/prd-0012-battery-gauge-colors`
- Owner: Frederik
- Changes: [PRD 0004](0004-daily-use-power-and-lifecycle.md) F6 and F7 (the colors of the charge level)
- Touches: `firmware/handpan/play.c` (`battery_gauge`), `firmware/shared/daily.c`, `firmware/shared/daily.h`, `tools/test_daily.c`,
  PRD 0004 F6 and F7

## Problem

Vol+ and Vol− together show the charge level for 2 s (PRD 0004, F7). The color shows the state:

- White: on battery.
- Red: on battery and low.
- Amber: on USB and charging.
- Green: on USB and full.

The white is very similar to the light blue of the volume ring (Frederik). A glance does not tell the
two rings apart. Four colors are also too many to remember: Frederik did not know about them.

## Goal

1. The battery ring never looks like the volume ring.
2. The color tells the charge at a glance, and you can see whether the Orba charges, with no colors to learn.

## Users

| User | Wants |
| --- | --- |
| Frederik | to see at a glance how full the battery is, and whether it charges |

## User stories

1. I press Vol+ and Vol− on battery. The ring is green, yellow or red. I know at once how full it is.
2. I press Vol+ and Vol− on USB. The ring pulses: the Orba charges. A steady ring on USB: it is full.
3. I press Vol+ or Vol− alone. The blue volume ring looks nothing like the battery ring.

## Scope

### In scope

- The colors and the pulse of the battery ring.

### Out of scope

- The gesture, the 2 s, the LED count (1 to 8 LEDs from 3.695 V to 4.12 V): as in PRD 0004.
- The low-battery LED on pad 8 (PRD 0004, F5).
- The volume ring.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The color of the ring shows the level, on battery and on USB: green with 4 to 8 LEDs, yellow with 2 or 3 LEDs, red with 1 LED or when the battery is low (PRD 0004, F5). White and amber are not used. |
| F2 | While the Orba charges (`power_charging()` or `power_charger_on()`, as today), the ring pulses slowly: about 1 s per pulse, between about 30 % and 100 % brightness. On USB without charging (full), the ring is steady. On battery, the ring is steady. |
| F3 | No battery color is close to the volume blue. Frederik checks it by eye on the Orba. |
| F4 | The choice of the color and of the pulse is portable logic in `daily.c`, with a host check in `tools/test_daily.c` that fails when it breaks (PRD 0004, F10). |
| F5 | PRD 0004 F6 and F7 are updated to point to this PRD. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F2, F4 as failing checks in `tools/test_daily.c` | they fail on `main` |
| M2 | F1–F5 | the project's checks pass; `make -C firmware/handpan` builds |
| M3 | Frederik checks it on the Orba | on battery, then on USB while charging; next to the volume ring |

## Decision records

Taken with Frederik:

- **The color shows the level, a pulse shows charging.** It replaces the colors of PRD 0004 (white, red, amber,
  green). Only two things to remember: the color is the charge, the pulse is charging.
- **Not chosen: green, yellow and red without a charging sign.** You could no longer see whether the Orba charges.
- **Not chosen: one color for all states.** No warning color for a low battery, and the LED count alone is not
  exact on USB.

## Open questions

1. The thresholds (green from 4 LEDs, yellow at 2 and 3) are a first guess. Frederik sets them after M3.
2. The pulse speed (about 1 s) and the yellow (it must look different from green and red on the Orba LEDs): set by
   eye in M3.

Answered (M3): the pulse (1 s) stays. The thresholds and the yellow stay as built: Frederik saw only green
(4 of 8 LEDs) and keeps them until a low battery shows a problem.

## Test session

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin` (Vol+ held at power-on for DFU). Colors in
`daily_gauge_color` (`firmware/shared/daily.c`): green 0, 220, 0; yellow 220, 170, 0; red 255, 0, 0; the pulse 1 s, smooth,
30 % to 100 %.

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `orba` | M3 | On battery: Vol+ and Vol− (the gauge), then Vol+ alone (the volume ring). Plug in USB, Vol+ and Vol− again | On battery a steady green, yellow or red ring; on USB it pulses while charging. Does it look different from the volume ring? Is the yellow clearly yellow? The pulse speed? **Done:** green at 4 of 8 LEDs, the pulse on USB works. Yellow and red not seen (the battery was at 4 of 8). Frederik: assume they work; a fix, if needed, goes into a later PRD |
