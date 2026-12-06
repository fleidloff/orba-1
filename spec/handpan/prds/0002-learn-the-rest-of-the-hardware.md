# PRD 0002: Learn the rest of the hardware

- Status: done, checked by Frederik. Was PRD 0003
- Owner: Frederik
- From: [architecture.md, Gaps before a firmware for daily use](../docs/architecture.md#gaps-before-a-firmware-for-daily-use),
  [PRD 0001](0001-own-firmware-on-the-orba-1.md) (open questions)
- Touches: `spec/hardware/hardware.md`, `spec/handpan/docs/architecture.md`, `spec/hardware/reverse-engineering.md`, new test images
  in `firmware/handpan`, `tools/read_status.py`

## Problem

Our firmware plays, reads the pads and lights the LEDs, but only in test runs of a minute on USB. Before Frederik can
use it every day, and before the handpan ([PRD 0003](0003-handpan-with-9-notes.md)) can be built, we must know more:

- **On battery** our firmware does not know the charger, the battery limits or how to turn the Orba off. A wrong
  guess can overcharge the cell, run it too deep or let it overheat.
- **Settings** (scale, root, tempo, room sound, vibration) cannot be stored yet.
- **PRD 0003** needs the motor with a strength (PWM), the accelerometer for a knock on the body (the bump), and CPU and RAM for 9 notes,
  drums, bass, reverb and delay.
  The audio interrupt already uses 46 % of its time. The pads are read about 1,400 times a second, most of them
  probably old frames.

## Goal

1. Every gap in the table below is closed: we know how the part works, a test on the Orba confirms it, and
   `hardware.md` or `architecture.md` says how our firmware must use it.
2. After this PRD, a firmware can run on battery safely, turn the Orba off, keep its settings, and give PRD 0003
   everything it needs.

## Users

| User | Wants |
| --- | --- |
| Frederik | an Orba that runs on battery without risk, and the knowledge to build PRD 0003 |
| A later session | one place that says what is known, what is measured and how |

## User stories

1. I unplug USB and play for an hour on battery. The Orba stops before the battery runs flat.
2. I plug in USB. The Orba charges, and charging stops when the battery is full or too warm.
3. I press power. The Orba turns off and stays off.
4. I set a scale and a tempo, turn the Orba off and on. Both are still there.
5. I feel the beat in my hand at different strengths.
6. I tilt the Orba forward and back, and the firmware sees the angle.

## Scope

### In scope

What we must learn (L), in this order (safety first):

| ID | Gap | Needed for |
| --- | --- | --- |
| L1 | **Charger:** the IC, its control and status lines (candidates PC2, PC3, PD2, PB9, PA10), what the stock firmware does with them (the 0.15.x notes: charge restart after 5 minutes, cycling, overtemperature), and what the hardware does without firmware | battery use |
| L2 | **Battery:** voltage (PC1 via ADC3 ch 11, PC13 on; scale 0.0016125 V per count), temperature (PB0 / PB1 on ADC1 / ADC2 are candidates), the stock limits (power-off below 3.695 V, overtemperature) | battery use |
| L3 | **Power:** what PB15 does (latch?), how the stock firmware turns the Orba off (`FUN_2002CB90`), the power button in hardware, the state while USB is plugged in | battery use |
| L4 | **Settings storage:** erase, write and read a free internal flash sector (sector 3, 0x0800C000, 16 KB) and survive a power cycle | settings |
| L5 | **Audio load:** the audio interrupt below 25 % of its block time (voices in DTCM, skip silent voices); the RAM a reverb and a delay need | PRD 0003 (9 notes, drums, bass, reverb, delay) |
| L6 | **CapSense rate:** read on the PB12 rising edge (as stock), count new versus repeated frames, measure the touch latency; the order of the pads and their 3 sensors around the ring; the signal of soft, hard, resting and pressing touches and of the middle and the edge of a pad | PRD 0003 (latency, dial, strength, pressure, position) |
| L7 | **Motor PWM:** TIM3 channel 1 on PC6 (shared timer with the volume on channel 3), the smallest duty that starts the motor, whether strengths feel different, the shortest pulse you can feel | PRD 0003 (vibration off, low, medium, high) |
| L8 | **IMU:** run the stock setup (hardware.md, IMU), read WHO_AM_I and the accelerometer; the peaks of a knock, a pad strike and the running motor; the built-in single-tap detector; the tilt and roll angles | PRD 0003 (bump), [experiment PRD 0005](../experiment-prds/0005-tilt-and-roll-gestures.md) (tilt, roll) |

Nice to know, only if it comes cheap on the way:

- The DAC on HW 1 and the LED driver part number.
- PB9, PA10, PC14, PC15 (the stock firmware sets them, we do not know why).
- Bytes 50–99 of a CapSense frame, and the CapSense commands other than 0.
- Whether the untested upper 448 KB of internal flash works.
- The W25Q40 layout, and a full backup of it (method: our image reads it into RAM in chunks, jumps to DFU, the Mac
  reads the RAM; never write it).
- SWD on P3: needs a Tag-Connect TC2050 cable and an ST-Link.

### Out of scope

- The speaker test and PB4 low: they are PRD 0001, M4.
- Building PRD 0003 features.
- Changing the ESP32 or CapSense firmware, Bluetooth, USB.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Every L closes with a section in `hardware.md` (facts, with "stock", "measured" or "likely") and, where the firmware must act, a rule in `architecture.md`. |
| F2 | Research runs read-only first: disassembly, then test images that only read pins and ADCs and log them in the status block. |
| F3 | No test drives a charger candidate pin (PC2, PC3, PD2, PB9, PA10) away from its stock level until L1 says what it does. |
| F4 | Battery tests run only with Frederik next to the Orba. A test on battery ends by itself within 10 minutes. |
| F5 | Flash writes in L4 touch only sector 3, and only when the image is smaller than 48 KB (sectors 0–2). Never the option bytes, never the W25Q40. |
| F6 | A time series for L1–L3: a sample every second (battery voltage, PB0 / PB1 ADC, PC2, PC3, PB9, PA9, PB4). It goes into the test log at 0x20020000, not `debug[]` (47 words hold less than a minute). `tools/read_status.py` writes it to `build/device/log_21.csv`. |
| F7 | After every session the stock firmware is back, unless Frederik says otherwise. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | Disassemble the stock charger, battery and power code: `FUN_080090CC`, `FUN_20012E68`, `FUN_200220B8`, `FUN_2002CB90`, the ADC1 / ADC2 users, the overtemperature path | a charger and power section in `hardware.md`, marked "stock" |
| M2 | Probe image (F6): log the lines and ADCs for 5 minutes. Frederik plugs and unplugs USB during the run | the log matches M1, or M1 is corrected |
| M3 | Power test: on battery, our image sets PB15 low | the Orba turns off; `hardware.md` says how to turn it off |
| M4 | Charger rules: what our firmware must do (or leave alone) to charge safely; a test on USB with the battery half full | charging starts and stops as the stock firmware does |
| M5 | Settings in sector 3: write, power cycle, read back | the value survives; the write code and the rules are in `architecture.md` |
| M6 | Audio load (L5) and CapSense rate (L6) | the status block shows the audio interrupt below 25 % and the share of new frames |
| M7 | Motor PWM (L7) and IMU (L8) | Frederik feels the strengths; the status block shows WHO_AM_I, knock peaks and the tilt angle |
| M8 | Frederik checks the docs | `architecture.md` has no open gap left, or each left one is out of scope by decision |

## Test session

Built (branch `feat/prd-0002-hardware`). Each image ends in DFU, then `python3 tools/read_status.py`
prints the status block and saves the log. Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/<image>.bin`.
Headphones in for `probe_pads` (volume 30). Order: short and USB-only first, the battery test last.

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `probe_settings` | M5 | Flash. After 4 s the LEDs show the boot count (green = all checks passed). Read the status. Then a real power cycle: unplug USB, hold power until off, plug USB, short press on power (it boots from flash). Read again | `debug[7]` 1 both times; `debug[1]` 1, then 2; `debug[5]` is the erase time. **Done:** passed both times, boot count 1 then 2, erase 219 ms, save 150 µs |
| 2 | `probe_pads` | M6 | Self-paced: each part waits for a Vol+ press (blinking LEDs) and starts when you let go. Part 0 (8 white LEDs): 10 s hands off. Then 7 steps of 6 s, step n shows n blue LEDs: 1 soft taps on pad 1, 2 hard taps on pad 1, 3 a finger resting lightly on pad 1, 4 pressing pad 1 firmly, 5 taps on the left edge of pad 1, then the right edge, 6 one slow slide around the ring from pad 1 to pad 8, 7 taps on the center | `isr_max_cycles` below 72,000 (25 %); `debug[0..6]` frame rates; `log_23.csv`. First run (speaker, not self-paced): 58,237 cycles (20 %); old way 2,219 frames/s, 89 % repeats; rising edge 453 frames/s, no repeats, 1.35–3.9 ms apart; PB4 low without headphones. The touch steps were out of step. **Done (second run, self-paced):** 57,322 cycles (20 %); old way 2,770 frames/s, 89 % repeats; rising edge 459 frames/s, 1 repeat, 0.47–3.9 ms apart; touch signals and sensor layout in hardware.md. `debug[6]` counts loop passes, not time: not meaningful |
| 3 | `probe_motion` | M7 | Self-paced: before step n, n blue LEDs blink; Vol+ starts it. 8 steps: 1 lie still, pads up (5 s); 2 knock on the body about once a second (10 s); 3 play the pads soft and hard (10 s); 4 hands off, the motor runs (5 s); 5 tilt forward and back, then roll left and right (15 s); 6 the motor ramps up: press Vol+ when you first feel it; 7 three strengths twice: say whether you can tell them apart; 8 short pulses: press Vol+ at the first one you feel | `debug[0]` 0x69 or 0x6A; peaks, taps, angles, start duty, shortest pulse; `log_24.csv`. **Done:** LSM6DSL (0x6A); knocks 2.1–5.6 g, pad strikes ≤ 2.1 g, motor 0.16 g; chip taps 7 of 16 knocks, 0 false; pitch −55° to +48°, roll −86° to +69°; motor felt from 20 %, 30 / 65 / 100 % clearly different, shortest felt pulse 30 ms |
| 4 | `probe_power` | M2, M4 | Battery about half full. Flash; pad 1 green = USB, pad 3 blue = charger enabled, pad 2 orange = charging. After 1 min unplug USB, 2 min later plug it in again. Stay on USB as long as you like (charging should start below 3.92 V and stop at 4.12 V). Vol+ ends the run | `log_21.csv` matches [hardware.md, Power and charger](../../hardware/hardware.md#power-and-charger-stock-01513-decoded). **Done** (short way, no full charge): PD2 low starts the charge within 2 s, PD2 high (a short Vol− press) stops it at once; PC2, PA9 and PB1 follow USB; battery 3.86–3.91 V; log of 192 s |
| 5 | `probe_power` | M3 | Flash again, unplug USB, hold Vol− for 2 s: all LEDs red, then PB15 goes low | the Orba turns off. Without USB it also turns off by itself after 10 minutes. **Done on USB instead:** PB15 low turned the Orba off on USB three times, with the charger off and while charging. On battery it follows from that |
| 6 | stock | F7 | Restore stock ([hardware.md, Development loop](../../hardware/hardware.md#development-loop)) | stock boots. **Done:** flash read back equal to the backup, stock answered "Detected HW Version: 1" |

Done: the measured values are in `hardware.md`, and each gap in `architecture.md` is closed or named as open.

## Decision records

Taken with Frederik:

- **This PRD comes before the handpan (PRD 0003).** L1–L4 make battery use safe, L5–L8 are what PRD 0003 needs.
  It was PRD 0003. The metronome controls (the old PRD 0002) are parked as
  [experiment PRD 0002](../experiment-prds/0002-metronome-controls.md).

Taken by Claude while Frederik was away, for his review:

- [ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md): the charger is off unless `power_task` runs
  the stock rule. Our images had left it on.
- [ADR 0006](../adrs/0006-settings-in-flash-sector-3.md): settings in internal flash sector 3 (this answers the
  old open question 1).

## Open questions

1. Is the charger IC a bq2407x (or similar)? A look at the chip marking with a loupe would settle EN1 / EN2 (PA10,
   PB9) and the behavior without firmware.
