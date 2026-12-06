# How we did it

How we got our own firmware onto a closed device whose maker had stopped supporting it. The full reference is in
[spec/hardware/hardware.md](../spec/hardware/hardware.md) and
[spec/hardware/reverse-engineering.md](../spec/hardware/reverse-engineering.md). This page tells the story.

## The start

Artiphon ended support for the Orba 1 in 2025. Frederik had one, and a first, small goal: an acoustic metronome
([PRD 0001](../spec/handpan/prds/0001-own-firmware-on-the-orba-1.md)). That goal needed the answer to a bigger question:
can we run our own code on it at all, and get back to stock every time?

The Orba has 3 chips with their own firmware. We changed only one of them, the STM32F730. It does USB, the audio and
the power. The ESP32 (Bluetooth) and the Cypress CapSense chip (the pads) keep their stock firmware
([ADR 0001](../spec/handpan/adrs/0001-own-firmware-on-the-stm32-only.md)).

## Step 1: look, but do not touch

At first we only read. Nothing was written to the Orba until we had backups.

- **USB.** The Mac showed the Orba as USB audio, a serial port and MIDI. Its product ID, 0x5740, is the one of ST's
  USB example code. That pointed to an STM32.
- **The update package.** The Orba desktop app carries the whole firmware update inside its own binary, as a zip.
  A search for zip headers found it: the STM32 hex, the ESP32 images, the CapSense image, the flash tools and the
  release notes. `tools/extract_stock_fw.py` does this on your own copy of the app.
- **The release notes** named the three chips, a DAC on newer boards, and charger logic in the STM32.
- **The hex** had two parts: 64 KB of code for the flash, and 122 KB of code that runs from RAM.
- **DFU mode.** With Vol+ held at power-on, the chip starts ST's ROM bootloader. `dfu-util` can then read and write
  the flash. This is hardware, so it works whatever is in the flash. This is the safety net of the whole project.
- **The protection level.** The option bytes showed read protection level 0: everything can be read and written.
- **Backups.** We read the full flash, the option bytes and the OTP area, before any write. The first 64 KB matched
  the hex byte for byte.

## Step 2: read the stock code

The stock firmware tells you how the board is wired, if you can read it.

- **Peripheral addresses.** [Capstone](https://www.capstone-engine.org) disassembled the code. The addresses in its
  literal pools showed which peripherals the code uses.
- **The pin map.** A small register tracker (`tools/re/sim.py`) follows each call to the GPIO init function and
  recovers its arguments. That gave every pin with its function.
- **Readable C.** [Ghidra](https://ghidra-sre.org) in headless mode decompiled 1,098 functions. The stock code calls
  most functions through registers, so Ghidra finds them only when a script marks every code pointer. A second
  script (`tools/re/annotate.py`) replaces raw constants with peripheral names, function names and strings.
- **The chips.** Each chip answered to its own commands: the flash ID command, the IMU's WHO_AM_I register, the
  register map of the LED driver.
- **Photos** of an opened Orba (online, not ours) showed the real marking of the main chip, and a likely debug
  footprint.

## Step 3: our first code

The first images were tiny, and each test had **one signal that we could see or hear**:

1. A buzz from the haptic motor: our code runs.
2. The LEDs: the I2C bus to the LED driver works.
3. A clean jump back into DFU mode at the end: we can read the results.

That jump led to the **status block**: our test images write their numbers to a fixed RAM address, then jump into
the ROM bootloader. The RAM survives the jump, so `tools/read_status.py` reads the numbers over DFU. This gave us a
measurement tool on a device without a screen and without a debugger.

## Step 4: learn the rest of the hardware

A firmware for daily use needs more than sound. [PRD 0002](../spec/handpan/prds/0002-learn-the-rest-of-the-hardware.md)
closed the gaps with probe images, one per topic: the charger and the battery, the power off, the settings in
flash, the speaker, the audio load, the pad chip, the motor and the motion sensor.

The battery came first. Without the stock charger rule, the battery can overcharge. We decoded the rule from the
stock code, measured it on the Orba, and made it a hard rule: the charger stays off unless our firmware runs the
stock rule ([ADR 0005](../spec/handpan/adrs/0005-charger-off-unless-the-stock-rule-runs.md)). Whether an Orba that is off
charges on USB stayed open until daily use: it does.

## Step 5: a firmware for every day

Then came the instrument: the 9-note handpan of [PRD 0003](../spec/handpan/prds/0003-handpan-with-9-notes.md), and daily
use in [PRD 0004](../spec/handpan/prds/0004-daily-use-power-and-lifecycle.md): power button, auto-off, low battery, a
watchdog, and a restart after a crash. After 3 crashes in a row the firmware blinks and stays off, so it cannot loop
for ever. Since then our firmware is on Frederik's Orba every day. Each feature after that has its own PRD.

## How we worked

- **Read-only first.** Backups before any write.
- **One observable signal per test**, so each failure points to one cause.
- **Copy the stock settings** (pins, clocks, audio format, LED registers) instead of datasheet defaults. They run on
  every stock boot, so they are safe on this board.
- **Never write the option bytes.** DFU mode is hardware, so we never needed to.
- **Sound on the computer first.** All synthesis is portable C. Host tools render it as WAVs and check it before it
  goes onto the Orba.
- **Frederik's ear decides.** The logs show timing and levels. Only a person can judge how a note feels. Frederik
  played each test build; Claude (an AI assistant) read the code, the status block and the logs, and wrote most of
  the code and the specs.

## Mistakes we made

| Mistake | What happened | Lesson |
| --- | --- | --- |
| The chip, three times | First guess STM32F730, then DFU showed 512 KB and we switched to F722/F723, then the photo showed F730 | The ROM bootloader shows the memory map of the chip family, not of the part. Trust the marking. |
| The boot address | We read a struct with wrong field offsets and concluded that the Orba now always boots into DFU. The next power cycle booted stock. | Check offsets in the vendor source. Test a claim on the device before you build on it. |
| The first image lit nothing | It set only the pins it needed. The LED driver depends on a pin that stock sets high at the start. | Start from the stock pin levels. |
| 20 s became 20 minutes | A timeout counted loop passes, and each pass waited for an I2C timeout | Every timeout counts real time. |
| The jump back into DFU failed | The ROM did not show up on USB | Leave the CPU as a reset would: USB reset, interrupts cleared, vector table at the ROM, interrupts on. |
| A power cycle that was not one | With USB connected, the stock "off" keeps the chip running | Unplug USB first. |
| Each LED one pad off | We copied two stock tables, but missed a "+1" in the code between them | Follow the whole path from the input to the output, not only the tables. |
| The battery read 7 % low | A full cell read 3.84–3.92 V, so the gauge never showed more than 4 of 8 LEDs | The battery divider has a high impedance. It needs a long ADC sampling time (480 cycles, not 3). |

## Measurements that surprised us

| What | Number | How we measured it |
| --- | --- | --- |
| Flash of the main chip | 64 KB, though DFU shows 512 KB | The chip marking, and the flash-size register. The upper 448 KB read as erased, and ST does not test them. That is why stock loads 122 KB of code from a second flash chip into RAM. |
| Pad frames | 2,770 frames a second when polled, 89 % of them repeats. 459 new frames a second when read on the chip's ready edge. | `probe_pads`, frames counted in the status block. The constant polling seems to slow the pad chip down. |
| Touch to sound | about 2.2 ms for a pad frame (3.9 ms at most), plus one or two audio blocks of 1.33 ms | the status block of the test image, from the frame read to the audio out |
| Knock or strike | knocks on the body peak at 2.1–5.6 g, pad strikes at 2.1 g or less, the motor at 0.16 g | `probe_motion`. A software threshold of 2.5 g finds 15 of 16 knocks and no strike. The sensor's own tap detector found fewer than half. |
| The motor | felt from 20 % duty. The shortest pulse that you feel is 30 ms at full duty. | `probe_motion`, by hand |
| Audio load | 46 % of the audio time at first, 20 % after we moved the voices into the fast RAM (DTCM) and skipped silent ones | the CPU cycle counter in the audio interrupt |
| The busiest case today | 36.4 % of the audio time, under our limit of 40 % ([ADR 0007](../spec/handpan/adrs/0007-audio-load-budget-40-percent.md)) | drums 8, bass 8, a drone, full room, many hard notes and chords, for about 3 minutes |
| Flash left | 472 bytes of 48 KB | `arm-none-eabi-size` after each change. Flash is the tightest limit. A reverb echo was removed for 960 bytes. Then the settings moved into the untested flash sector 4, which gave the code 16 KB more (PRD 0025). |
| Battery reading | 3 ADC cycles: 3.84–3.92 V for a full cell. 480 cycles: 4.17–4.20 V. | against the stock firmware's gauge (8 of 8) and the chip's internal reference |
| Settings in flash | sector 3: a save 150 µs, an erase 219 ms. Sector 4: a save 625 µs, an erase 465 ms | `probe_settings`. In sector 4 only one save in 1,024 needs an erase. |
| A flat hand | its pads land up to 20 ms apart, and the center under a hand reads mostly 80–190, against 0–20 for single strokes | the test log of the test image `probe_drum` ([experiment PRD 0010](../spec/handpan/experiment-prds/0010-hand-drum.md)). This is how the hand drum tells a bass from a tone. |

## What we learned about sound

- **The ear does not hear rms.** The soft-pad drone had the same rms as the other drones, but it was 8–10 dB quieter
  by ear. It had almost no energy above 250 Hz. We now balance by A-weighted level
  ([PRD 0019](../spec/handpan/prds/0019-soft-pad-loud-enough.md)).
- **Rice, not water.** The first rain stick used decaying sines at random pitches. It sounded like filling a bottle
  with water. A one-cycle click per grain sounds like rice in a wooden tube
  ([PRD 0011](../spec/handpan/prds/0011-rain-stick.md)).
- **Crackles have high peaks.** The rain stick peaks at 21 times its rms, so its level is set by its peak.
- **Nice is not enough.** Of 12 sound candidates, Frederik found many "nice but too similar". He kept the ones that
  sound like clearly different instruments ([PRD 0007](../spec/handpan/prds/0007-handpan-sounds.md)).
- **The FPU flags cost time.** On the Cortex-M7 each float compare copies the FPU flags to the core (`vmrs`) and
  branches. In a per-sample loop this made the soft pad the most expensive drone
  ([PRD 0008](../spec/handpan/prds/0008-drones.md)).
- **Subtle is enough.** The metal tick of a hard strike started at 16 dB under the note. Frederik asked twice for
  less. It is now 19 dB under the note ([PRD 0020](../spec/handpan/prds/0020-metal-on-hard-strikes.md)).

## Still unknown

- The DAC of HW 0 and 1 boards, the charger chip and the amplifier: their markings are too small on the photos.
- What half of each pad frame carries: those bytes always read 0xFFFF.
- Whether the upper flash above sector 4 works. Sector 4 (64 KB) passed our test.

More in [reverse-engineering.md, Still unknown](../spec/hardware/reverse-engineering.md#still-unknown).

## The tools

| Tool | Does |
| --- | --- |
| `dfu-util` | reads and writes the flash in DFU mode |
| `tools/extract_stock_fw.py` | the stock firmware from your copy of the Orba app |
| `tools/re/image.py` | loads the stock hex, a Capstone disassembler that resolves literal pools |
| `tools/re/sim.py` | a register tracker: the arguments of each init call |
| `tools/re/ghidra/` | Ghidra scripts: the memory map, every function, one decompiled file |
| `tools/re/annotate.py` | names for the raw constants in the decompiled code |
| `tools/read_status.py` | the status block and the test log of our test images |

How to run them: [reverse-engineering.md, Tools](../spec/hardware/reverse-engineering.md#tools).
