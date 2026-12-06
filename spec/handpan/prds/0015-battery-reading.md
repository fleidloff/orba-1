# PRD 0015: A true battery reading

- Status: done, checked by Frederik in daily use ("didn't experience any issues", the auto-off after
  10 minutes works), on `feat/prd-0015-battery-reading`
- Owner: Frederik
- Changes: [PRD 0004](0004-daily-use-power-and-lifecycle.md) (F5, F7: the low-battery LED and the gauge now see the
  real voltage), [PRD 0012](0012-battery-gauge-colors.md) (the colors follow the real level)
- Touches: `firmware/shared/power.c` (`power_init`, `power_battery`), `firmware/handpan/play.c` (the reading check of the test
  image), `spec/hardware/hardware.md` (Power and charger), `spec/handpan/docs/architecture.md` (gaps table)

## Problem

Frederik charged the Orba on USB for more than an hour. The gauge showed 4 of 8 LEDs before and after. It never
shows more than 4.

**Measured: the battery is full, and our reading is about 7 % too low.**

| Reading | Result |
| --- | --- |
| Stock 0.15.13, on battery, one press on power | 8 bright LEDs: stock reads 4.12 V or more |
| `power_battery` in `play`, on USB, the charger still off (ADC3, PC1, 3 cycles of sampling, 50 samples) | 3.839 V, 3.882 V and 3.915 V in two runs |
| VDDA from VREFINT (`VREFINT_CAL` 1489, VREFINT 1497) | 3.282 V: the 3.3 V scale is right within 0.5 % |
| PC1 on ADC1, 480 cycles of sampling, 16 samples | 2603 counts = 4.17–4.20 V: a full cell |

- The divider on PC1 has a high impedance. 3 cycles of sampling are too short for it: the reading is about 0.3 V
  low and moves by up to 80 mV from run to run.
- Stock also sets 3 cycles (`0x200220B8`: HAL channel config with sampling time 0) and the same scale, but reads a
  full cell. Why is not known.
- The gauge, the color, the charger rule and the low-battery rules all use this reading. So in `orba` today:
  - A full battery shows 4 green LEDs.
  - On USB the charger rule sees less than 3.92 V all the time and never 4.12 V. The charger is always on, and
    only the charger IC's own end of charge (likely 4.2 V) stops it. ADR 0005 wants the stock stop at 4.12 V.
  - On battery the cut (a read 3.695 V) comes at about 4.0 V real, and the low-battery LED (a read 3.75 V) at
    about 4.05 V real. The Orba turns off with more than half of its charge left.
- The earlier measurements are low by the same amount: "3.86–3.89 V at rest, 3.91 V while charging"
  (`probe_power`, in `hardware.md`).

## Goal

1. The gauge shows the real charge: 7 or 8 LEDs for a full battery.
2. The charger starts and stops at the stock voltages, as ADR 0005 wants.
3. On battery, the Orba plays until the battery is really low.

## Users

| User | Wants |
| --- | --- |
| Frederik | to trust the gauge, and to play as long as the battery allows |

## User stories

1. I unplug a full Orba and press Vol+ and Vol−. I see 7 or 8 green LEDs.
2. I play on battery for a long session. The LEDs go down step by step, then yellow, then red. Only then the Orba
   turns off.
3. I plug a full Orba into USB. The charger stays off; the gauge does not pulse.

## Scope

### In scope

- The battery reading (`power_battery`): sampling time, ADC, number of samples.
- A check of the reading in the test image `play`.
- The docs: the corrected numbers in `hardware.md`.

### Out of scope

- The thresholds (3.695 V, 3.75 V, 3.80 V, 3.92 V, 4.12 V) and the gauge scale. They stay as they are; only the
  reading becomes true. A change goes into a later PRD, after daily use.
- A VDDA correction from VREFINT. The 0.5 % (about 20 mV) error makes the Orba stop charging and turn off a bit
  early: the safe side.
- **Charging while off, and the charger in DFU (on hold).** The power bank test showed no charge with the Orba off,
  but the cell was full, so it proves nothing. Frederik repeats the power bank test in daily use when the gauge
  shows 6 LEDs or fewer (see "Find out in daily use"). A later PRD builds a charge state (dark, `power_task`
  running, as stock "off" on USB) only if that test shows no charge.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | `power_battery` reads PC1 on ADC1 (channel 11) with 480 cycles of sampling, through `power_adc`. The ADC3 setup goes away. One reading takes less than 1 ms. |
| F2 | The scale stays at 0.0016125 V per count (stock). |
| F3 | The test image `play` logs, once at the start: VDDA from VREFINT, and the reading at 480 cycles; and during the run: the lowest and the highest `power_battery`. |
| F4 | The charger rule, the gauge, the colors and the low-battery rules stay as they are; they get the true reading. |
| F5 | `hardware.md` gets the sampling-time rule and the new measurement; the older numbers get a note that they are about 7 % low. PRD 0004 and ADR 0005 are not changed. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F3 | `make -C firmware/handpan` builds; the project's checks pass |
| M2 | Frederik checks it on the Orba (tests 1 and 2) | the reading matches a full cell, the charger stays off, the gauge shows 7 or 8 |
| M3 | F5 | the docs match the measurement |

## Tests on the Orba

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/<image>.bin` (Vol+ held at power-on for DFU). After the
tests, flash `orba` back. No test takes more than 2 minutes.

| # | Image | M | Steps | Look for |
| --- | --- | --- | --- | --- |
| 1 | `play` | M2 | On USB: start, wait 30 s, end with Vol+ and Vol− held 2 s, read the status | `debug[32]` (the first reading), `debug[36]` and `debug[37]` (the lowest and the highest) 4.1–4.2 V (the battery is full today), the spread under 20 mV; `debug[35]` (VDDA) near 3282 mV; the charger never on (`debug[13]` 0), because the cell is above 3.92 V; the longest loop with a battery reading (`debug[4]`, 1393 µs before) at most about 0.5 ms longer, `audio_err` 0. **Done:** 4.186 V first, 4.171–4.194 V; spread 23 mV (over the 20 mV guess; Claude suggests 30 mV, for Frederik's review: the gauge steps are 53 mV, the charger rule 200 mV, the low-battery rule needs 3 readings); VDDA 3282 mV; the charger never on; `debug[4]` 1902 µs (+509 µs); `audio_err` 0 |
| 2 | `orba` | M2 | Unplug, Vol+ and Vol− | 7 or 8 green LEDs. **Done:** 8 green (Frederik) |

## Find out in daily use

Frederik notes what he sees; Claude adds it to `hardware.md`. Still open at "done": no problem seen, the rows below are not measured yet.

| Situation | Note | It answers |
| --- | --- | --- |
| A long session on battery | how long it plays, when the LED turns yellow, red, when the Orba turns off | battery life with the true cut |
| The gauge shows 6 LEDs or fewer: turn the Orba off, plug in the power bank | does the power bank stay lit? | does an off Orba charge (for the charge-state PRD). **Answered (Frederik): it charges while off.** No charge-state PRD needed |
| The same gauge level, the Orba on, on the power bank | does the gauge pulse? | the charger starts below 3.92 V |

## Decision records

Taken with Frederik:

- **The hour of charging was with the Orba off** (Frederik: "definitely"), and the Orba is on USB all day while we
  flash it. This led to the first draft (a charge state).
- **No long tests** (Frederik). Tests take minutes; battery life and charge times are found in daily use.
- **The reading first, the charge state on hold** (Frederik, after the measurement). The battery was full; the
  4 LEDs came from the reading, not from a missing charge.

Taken by Claude, for Frederik's review:

- **ADC1 through `power_adc`, not a longer sampling time on ADC3.** `power_adc` already reads with 480 cycles and
  16 samples; one ADC setup less.
- **The thresholds stay.** They are the stock values; with a true reading they mean what stock means.

## Open questions

1. Why does stock read a full cell with 3 cycles of sampling? Not needed for the fix; it may matter if another
   reading (PB0, PB1) is ever used.
