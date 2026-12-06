# Development guide

How to build the firmware, test it on your computer and on the Orba, and add a feature. Read the
[warning and the safety rules](../README.md#rules-that-keep-your-orba-safe) first. The full reference is
[spec/handpan/docs/architecture.md](../spec/handpan/docs/architecture.md) (the firmware) and
[spec/hardware/hardware.md](../spec/hardware/hardware.md) (the board).

## Set up

1. Install the tools (macOS, Homebrew):

```bash
brew install arm-none-eabi-gcc arm-none-eabi-binutils dfu-util python
```

2. Clone the repository and build once:

```bash
git clone https://github.com/fleidloff/orba-custom-fw.git
```

```bash
cd orba-custom-fw && make -C firmware/handpan
```

3. **Back up your own Orba** before your first flash: [quick start, step 3](../README.md#3-back-up-your-flash).
   Without the backup there is no way back to stock.
4. Optional, to study the stock firmware: extract it from your own Orba app. It goes to `build/stock/`, which is
   git-ignored. Never commit it.

```bash
python3 tools/extract_stock_fw.py
```

The reverse-engineering tools (Capstone, Ghidra) are in
[reverse-engineering.md, Tools](../spec/hardware/reverse-engineering.md#tools).

## The code

- Plain C11 for the Cortex-M7, with registers and without a vendor library
  ([ADR 0002](../spec/handpan/adrs/0002-bare-metal-without-hal.md)). No HAL, no CMSIS, no libc, no heap.
- **The sound modules are portable C.** `handpan.c`, `drums.c`, `bass.c`, `ambience.c`, `room.c`, `rainstick.c` and
  `modal.c` also build on your computer. So do the logic modules `touch.c`, `controls.c`, `dial.c`, `daily.c`,
  `bump.c` and `handdrum.c`, and the USB audio class `uac.c`.
- The audio interrupt (`audio.c`, with the mix in `mix.c`) mixes one block of 64 samples at 48 kHz, 750 times a second. The main loop
  (`play.c`) reads the pads, the buttons and the motion sensor, and sets the lights.

The module list, the memory map and the interrupts: [architecture.md](../spec/handpan/docs/architecture.md).

## Build

```bash
make -C firmware/handpan
```

It writes `build/fw/<image>.bin` and prints the size of each image.

| Image | Is |
| --- | --- |
| `orba` | the daily firmware: `play.c` built with `DAILY`. It never ends, has a watchdog and restarts after a crash. |
| `play` | the test build of the same code. It ends after 10 minutes, or when you hold Vol+ and Vol− for 2 s, and jumps into DFU mode, so you can read its status. |
| `orba_fault`, `orba_hang` | `orba` that crashes on purpose 20 s after each start, to test the crash restart |
| `m4`, `m5`, `probe_*` | the bring-up and probe images of PRD 0001 and 0002 |

**Flash is the tightest limit.** An image must fit in 64 KB (flash sectors 0–3). Sector 4 holds the settings
([ADR 0011](../spec/handpan/adrs/0011-settings-in-flash-sector-4.md)). Until PRD 0025 the limit was 48 KB, and `orba` had
about 470 bytes left. Check `arm-none-eabi-size` after each change. To save
flash, the main-loop files (`COLD` in the Makefile) are built for size and optimized together at link time, and the
audio files (`HOT`) for speed ([ADR 0009](../spec/handpan/adrs/0009-main-loop-code-for-size.md),
[ADR 0010](../spec/handpan/adrs/0010-link-time-optimization-for-the-main-loop.md)). A new file goes into `COLD` or `HOT`.

## Test on your computer

Each host check builds the firmware modules with the tools in `tools/` and runs them. A check prints its results and
ends with exit code 1 when one fails. The renderers also write WAVs into `build/host/`: listen to them before you
flash.

```bash
mkdir -p build/host
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -DBAND_TRACE=band_trace -Ifirmware/handpan -Ifirmware/shared tools/render_drums.c \
  firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_drums -lm \
  && build/host/render_drums
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_handpan.c firmware/handpan/handpan.c \
  firmware/shared/modal.c -o build/host/render_handpan && build/host/render_handpan
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_ambience.c firmware/handpan/ambience.c \
  firmware/shared/modal.c -o build/host/render_ambience -lm && build/host/render_ambience
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_room.c firmware/handpan/room.c \
  firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_room -lm && build/host/render_room
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_touch.c firmware/shared/touch.c \
  -o build/host/test_touch && build/host/test_touch
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_bump.c firmware/shared/bump.c \
  -o build/host/test_bump && build/host/test_bump
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_controls.c firmware/handpan/controls.c \
  firmware/shared/touch.c firmware/shared/dial.c -o build/host/test_controls -lm && build/host/test_controls
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_dial.c firmware/shared/dial.c \
  -o build/host/test_dial -lm && build/host/test_dial
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_daily.c firmware/shared/daily.c \
  -o build/host/test_daily && build/host/test_daily
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_rainstick.c firmware/handpan/rainstick.c \
  firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_rainstick -lm \
  && build/host/render_rainstick
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_handdrum.c \
  firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_handdrum \
  && build/host/render_handdrum
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_handdrum.c firmware/handpan/handdrum.c \
  firmware/shared/touch.c -o build/host/test_handdrum && build/host/test_handdrum
```

```bash
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_usb.c firmware/handpan/uac.c \
  -o build/host/test_usb -lm && build/host/test_usb
```

| Check | Checks | WAVs in |
| --- | --- | --- |
| `render_drums` | the band, its variations, the bass and its follow rule | `build/host/band/` |
| `render_handpan` | the 9 notes, the sounds, the scales, the resonance, the glide, the tick | `build/host/handpan/` |
| `render_ambience` | the drones and the natural sounds, their levels (A-weighted) | `build/host/ambience/` |
| `render_room` | the reverb | `build/host/` |
| `test_touch` | strength, position, damp, the seam between two pads | |
| `test_bump` | the knock on the body and the tak from below | |
| `test_controls` | play mode, setup mode, the menus, the dial, tap tempo | |
| `test_dial` | the ring angle and the dial steps, with a recorded slide | |
| `test_daily` | the power button, the auto-off, low battery, the gauge | |
| `render_rainstick` | the rain stick and its level against the band | `build/host/rainstick/` |
| `render_handdrum` | the 3 hand drums and their grooves with the bass | `build/host/handdrum/` |
| `test_handdrum` | the hand drum strokes, with recorded touches | |
| `test_usb` | USB audio in: the descriptors, the host's volume, the music level, the feedback against a host clock off by ±200 ppm | |

**Before you push:** run all 13 host checks and `make -C firmware/handpan`. All must pass.

**Apple silicon only, for 2 checks.** `render_handpan` compares two renders bit for bit with a stored hash. The hashes
come from an arm64 Mac, where the compiler fuses `a * b + c` into one instruction. On x86_64 (an Intel Mac, most
Linux PCs) it does not, so these 2 checks fail ("renders bit for bit", "up to strength 0.7"), while the sound is the
same to the ear. The other checks pass on x86_64 too.

The README's sound sample has its own renderer, `tools/render_sample.c`. It has no checks. Its command is in
[CLAUDE.md](../CLAUDE.md) under Commands.

## Test on the Orba

The host checks cannot tell you how a note feels, or how long the audio interrupt takes on the real chip. For this,
use the test image `play`:

1. Put the Orba in DFU mode: unplug USB, turn the Orba off, connect USB, hold Vol+ and press power.
2. Flash the test image:

```bash
dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin
```

3. Play. End the run: hold Vol+ and Vol− for 2 s. The Orba jumps into DFU mode. Do this with the Orba on your
   computer, not on a phone: on a phone, the Orba is in DFU mode on battery as soon as you pull the cable, and it
   turns off. The status is then lost.
   If your computer's USB-C port does not find the Orba, use a USB-A to USB-C cable on a USB-A port (a hub or an
   adapter): a USB-A port gives power without the USB-C checks.
4. Read the status block and the test log:

```bash
python3 tools/read_status.py
```

It prints the status block and writes the test log to `build/device/log_30.csv`. The fields of the status block are
listed at the top of `firmware/handpan/play.c`. Important ones:

| Field | Means |
| --- | --- |
| `end` | why the run ended: `button`, `timeout`, `fault`, `hang`, `crashes` |
| `isr_max_cycles` | the slowest audio block, in CPU cycles. The limit is 115,200 (40 % of the block, [ADR 0007](../spec/handpan/adrs/0007-audio-load-budget-40-percent.md)). |
| `audio_err`, `i2c_err`, `cap_err` | errors of the audio DMA, the LED bus and the pad chip. They must be 0. |
| `debug[1]`, `debug[2]` | the touch-to-sound time, at most and on average (µs) |
| `debug[19]`–`debug[23]` | the slowest audio block per part: drums and bass, ambience, handpan, room, limiter |
| `debug[44]` | USB music: frames lost (underruns and overruns, low 16 bits), seconds with the stream open (high 16 bits) |

5. Flash the daily firmware back when you are done:

```bash
dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin
```

`orba.bin` covers flash sectors 0–3 at most, so your settings in sector 4 stay. To go back to stock, see
[Back to stock](../README.md#back-to-stock).

**Test the busy case** after each sound change: drums 8, bass 8, a drone, the room at 100 %, many hard notes and
chords, for a minute. `isr_max_cycles` must stay under 115,200.

## Rules for firmware code

The full list is in [architecture.md, Rules for firmware code](../spec/handpan/docs/architecture.md#rules-for-firmware-code).
These matter most:

- **The battery.** The charger stays off unless the image runs `power_task` about once a second. Never drive PD2
  low anywhere else ([ADR 0005](../spec/handpan/adrs/0005-charger-off-unless-the-stock-rule-runs.md)).
- **Never write the option bytes or the second flash chip (W25Q40).** Never send `?` or `w` to the stock serial port.
- **Every wait has a timeout in real time** (`millis()`), never a loop count.
- **Start from the stock pin levels** (`board_init`). Take register values from the stock code, and name the source
  in a short comment.
- **Every test image ends with `enter_dfu`**, so the status block can be read. The daily image never enters DFU.
- **Per-sample code** runs 48,000 times a second: no float compares (each costs a `vmrs` and a branch on the M7),
  integer phases, `__builtin_fabsf`, `__builtin_fminf` and `__builtin_fmaxf`. Code that does not run per sample or
  per strike carries `NOT_PER_SAMPLE` (built for size).
- **`float` only**, literals with `f`. No libm: `modal.c` has the math.
- **Balance levels by ear, by A-weighted level, not by rms** ([PRD 0019](../spec/handpan/prds/0019-soft-pad-loud-enough.md)).
- When `struct status` in `board.h` changes, change `FIELDS` in `tools/read_status.py` too.

## Add a feature

1. **Write a PRD.** Copy [spec/handpan/prds/0000-template.md](../spec/handpan/prds/0000-template.md) to the next free number. It
   says the problem, the goal, the requirements and the milestones. An idea that is not ready yet goes into
   [spec/handpan/experiment-prds/](../spec/handpan/experiment-prds/), numbered on its own.
2. **Write an ADR** for each architecture decision: [spec/handpan/adrs/0000-template.md](../spec/handpan/adrs/0000-template.md).
3. **Branch from `main`.** One branch per PRD, for example `feat/prd-0023-my-feature`.
4. **Host first.** Put the logic or the sound into a portable module. Add a host check that fails when the logic
   breaks. Render WAVs, and listen to them.
5. **Then on the Orba.** Flash `play`, play, read the status, and check the busy case.
6. **Update the docs.** `spec/handpan/docs/` and `spec/hardware/` hold the living reference. Update it when the architecture, the hardware
   knowledge or a rule changes. Update [the manual](manual.md) when a control changes.
7. **Commit** with [Conventional Commits](https://www.conventionalcommits.org) and a scope, for example
   `feat(handpan): ...`.

## Where things are

| You want to change … | Look in |
| --- | --- |
| what a pad, a menu or a button does | `firmware/handpan/controls.c`, checked by `tools/test_controls.c` |
| the lights | `firmware/handpan/play.c` (`lights`, `setup_lights`, the gauges) |
| the handpan notes, sounds, scales | `firmware/handpan/handpan.c` |
| the drums and their patterns | `firmware/handpan/drums.c` |
| the bass | `firmware/handpan/bass.c` |
| the drones and the natural sounds | `firmware/handpan/ambience.c` |
| the reverb | `firmware/handpan/room.c` |
| the mix | `firmware/handpan/mix.c` |
| the limiter and the audio output | `firmware/shared/audio.c` (shared with the looper) |
| power, auto-off, battery | `firmware/shared/daily.c`, `firmware/shared/power.c` |
| USB audio in (the Orba as a USB speaker) | `firmware/handpan/usb.c` (the USB device), `firmware/handpan/uac.c` (descriptors, volume, buffer, feedback), checked by `tools/test_usb.c` |
| the saved settings | `struct controls_saved` in `firmware/handpan/controls.h` (add a new layout version, keep reading the old one) |
| pins, clock, startup, DFU jump | `firmware/shared/board.c` (shared with the looper) |
