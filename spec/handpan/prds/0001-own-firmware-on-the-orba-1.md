# PRD 0001: Own firmware on the Orba 1, an acoustic metronome with grooves

- Status: in progress. M0, M1, M3 and M5 done. M4 done: headphones, speaker.
  Still open: Frederik's judgment of the sound. The handpan ([PRD 0003](0003-handpan-with-9-notes.md)) waits for this PRD
- Owner: Frederik
- Builds on: Artiphon's stock firmware 0.15.13, as the Orba desktop app 0.15.31 carries it
  (`tools/extract_stock_fw.py` copies it into `build/stock/`), and
  [holofermes/orba-protocol](https://github.com/holofermes/orba-protocol) (the SysEx control protocol)
- Would touch (first guess): everything. Nothing is built yet

## Problem

Frederik's Orba 1 is a dead end. Artiphon ceased operations and went into liquidation in 2025, and its apps no
longer work. Even when the apps worked, the device was not fun to play. Frederik wants a different instrument on the
same hardware: a metronome that sounds acoustic and plays grooves.

## Goal

1. Our own firmware runs on the Orba 1, and Frederik can always flash the stock firmware back.
2. The Orba plays a click and grooves that sound like real instruments (wood block, rim, shaker, kit), at a tempo
   and in a meter that Frederik sets on the device.

## What we know

### From USB, on Frederik's Mac

- The Orba enumerates as "Artiphon Orba", vendor ID 0x0000, product ID 0x5740, at 12 Mb/s (USB full speed). 0x5740
  is the product ID of ST's USB example code. The serial number `205D355E5931` has the format of an STM32 unique ID.
- It has 3 USB functions: USB audio ("Artiphon Orba Speaker"), a CDC serial port (`/dev/cu.usbmodem205D355E59313`)
  and USB MIDI.

### From the stock firmware in the Orba app

The app (`/Applications/Orba.app`, 0.15.31) contains the whole update package as embedded zip entries:

| File | Size | What it is |
| --- | --- | --- |
| `delorean_crc 0.15.13.hex` | 538 KB hex | STM32 firmware: 64 KB at 0x08000000, plus 122 KB of code at 0x20010000 (RAM) |
| `bootloader.bin`, `delorean.bin`, `partitions_singleapp.bin` | 24 KB, 686 KB, 3 KB | ESP32 firmware (ESP-IDF, Bluedroid), for Bluetooth MIDI only |
| `21_X0_CY8C_Touch_A0_2988ebe.cyacd` | 19 KB | Cypress CY8C CapSense firmware for the touch pads |
| `CHANGELOG_BETA.md` | 37 KB | Release notes: `delorean_software`, `esp32_bt`, `audio_engine`, `capsense` |
| `dfu-util`, `esptool`, `artiphon_esp32_programmer`, `orba_capsense_bootloader` | | The flash tools the app runs |

What this tells us:

- **Three programmable chips.** The STM32 does USB, the audio engine, the looper, MIDI and the power logic. The
  ESP32 (2 MB flash, 1 MB app partition) only does Bluetooth. A Cypress CY8C reads the pads and talks to the STM32.
- **More parts, found in M1:** a W25Q40 SPI flash (holds the RAM code), an LSM6DS3/LSM6DSL IMU, an IS31FL3236 LED
  driver (likely) for 8 RGB LEDs, and the DAC. The full table and pin map are in [hardware.md](../../hardware/hardware.md).
- **The STM32 is an STM32F730R8T6** (photo), Cortex-M7, 216 MHz, 256 KB RAM and 64 KB specified flash. DFU shows
  the family's 512 KB map. The stock firmware fills the 64 KB and loads 122 KB more code from the W25Q40 into RAM.
- **The STM32 is flashed through ST's ROM DFU bootloader.** Vol+ at power-on pulls BOOT0 low in hardware, so DFU
  works whatever is in flash (measured with our own image). The ROM bootloader lives in system memory: no flash
  write can erase it.
- **The DAC:** there are three board versions. A strap on PA3 tells them apart at boot. HW 2 ("X10") has a
  PCM1748E. HW 0 and 1 have another DAC with a different audio format. All three get 16-bit stereo at 48 kHz on
  SAI2 block B.
- **Battery charging and power-off are in the STM32 firmware** (0.15.10, 0.15.13: charge cycling, overtemperature,
  dead-battery power-off). Our firmware must do this too.

### From the community

- [holofermes/orba-protocol](https://github.com/holofermes/orba-protocol): the stock firmware's SysEx protocol over
  USB MIDI and Bluetooth MIDI (tempo, parts, effects), with Python and JS libraries. It reads and writes registers.
  It does not change the firmware.
- The Artiphon forum's "Orba hacking knowledge base" thread is gone with the company. Search snippets only.
- No known custom firmware, schematic or published pin map.

## The two ways

- **A. Own STM32 firmware (the goal).** Full control: our own sound engine, UI, grooves. We reuse the STM32 and the
  DAC, keep the CapSense chip's stock firmware and read the pads from it, and leave the ESP32 off at first. M1 found
  the pin map, the DAC path, the clocks, the LEDs and the buttons. Still open: the CapSense protocol, the charger
  and some outputs (amplifier, PC14, PC15). We have no debugger and no schematic.
- **B. Stock firmware, driven from outside.** A browser page sends notes and tempo to the stock firmware through
  holofermes' protocol. This works in days. But the sound stays Artiphon's synth engine. It does not sound acoustic,
  and the Orba stays a slave of a computer or phone. B does not reach Goal 2. B is good as a quick check of
  the speaker and the drum pads.

## Feasibility

- **Can we run our own code?** Yes, as far as the chip goes. M0 measured RDP level 0 and no write protection. DFU
  reads and writes all 512 KB.
- **Can we go back?** Yes. `build/device/` holds the read-only backup of the flash and option bytes, and it matches
  the app's 0.15.13 hex. `build/stock/` holds the full update with the 122 KB of RAM code. If our firmware touches
  only the STM32's internal flash, a restore writes `flash.bin` back. The RAM code stays where it is.
- **Is there room for acoustic sounds?** Tight, but yes. The F730 has 64 KB of specified flash, and our code needs
  most of it. Three ways, or a mix:
  1. Synthesize them: modal or noise-burst models of wood block, rim, shaker and kick. They fit in a few KB, and the
     sound depends on how well we tune them.
  2. Samples in the W25Q40, loaded into RAM at boot (256 KB RAM, about 2.5 s at 16 bit, 48 kHz, mono). The stock
     code and presets use part of the W25Q40, so this costs the quick way back to stock. We need a backup of it first.
  3. Samples in the untested upper 448 KB of internal flash. It reads as erased, and it may work. ST does not
     guarantee it, so we test it (write, read back, power cycle) before we trust it.
- **The 122 KB of code at 0x20010000** lives in the W25Q40 at offset 0x2000. The flash code copies it into RAM at
  boot and checks its CRC. Our firmware does not need it. If we never write the W25Q40, a restore of `flash.bin`
  brings the stock firmware back.

## Risks

- **The battery.** Without the stock charger logic, the battery can overcharge, run too deep or overheat. Our
  firmware must stop the charger until we understand it, or Frederik runs the Orba on USB with the battery
  disconnected.
- **Three board versions.** Our firmware reads the PA3 strap the same way the stock firmware does, and it sets the
  audio format to match. We still need to know which DAC HW 0/1 boards have.
- **The W25Q40.** It holds the stock RAM code and probably the presets. The DFU backup does not cover it. We never
  write it before we have a backup of it.
- **Option bytes.** A wrong option-byte write can set RDP level 2. That locks the chip for good. We never write
  option bytes other than `build/device/option_bytes.bin`.
- **Bricking.** Low: Vol+ at power-on reaches the ROM in hardware, and the power button turns the Orba off even
  when our image hangs. Only an option-byte write (RDP level 2) could lock the chip for good.
- **SWD.** P3 looks like a Tag-Connect TC2050 footprint. With a TC2050 cable and an ST-Link it would give us a
  debugger.
- **No debugger.** With no SWD access, a crash shows only as "nothing happens". Find the SWD pads (M2), or build
  a safe first image that only blinks an LED and returns to DFU.

## Milestones

| M | What | Check |
| --- | --- | --- |
| M0 | Frederik starts DFU mode (Vol+ at power-on). `dfu-util -l` reads the chip's memory map, and we read the option bytes. Read-only | done: 512 KB, RDP level 0, backup in `build/device/` |
| M1 | Disassemble the stock STM32 image: clocks, GPIO map, I2S/SAI and DAC, the SPI to CapSense and ESP32, LEDs, charger, where the RAM code comes from | done: pin map in `spec/hardware/hardware.md`. Open: the charger, the CapSense protocol |
| M2 | Read the chip markings (DAC, charger, amplifier, LED driver), find SWD pads | partly done from online photos of an X9 board: MCU, ESP32 module, connectors, buttons, battery, speaker, likely SWD footprint P3. The small chips stay unreadable |
| M3 | Read the HW version (serial `e`). Our first image: stock pin setup, a buzz, the pad LEDs breathe for 20 s, then a jump into the ROM | done: HW 1. Frederik felt the buzz and saw the LEDs. Status block: 19,329 I2C writes, no errors, 20.2 s. Stock restored and verified |
| M4 | A click from the speaker and headphones, at a set tempo | Headphones done: Frederik heard the click at 100 BPM, the beat LEDs flashed. Speaker done: Frederik heard the rock groove at volume 30 from the speaker (`probe_pads`, PRD 0002), PB4 read low (`hp_seen` = 1) |
| M5 | Technical proof (decided with Frederik): our firmware reads the 8 pads, the center and the 3 buttons (each lights its LED), and plays one groove with acoustic-sounding drums at a fixed tempo. The controls were PRD 0002, now [experiment PRD 0002](../experiment-prds/0002-metronome-controls.md) (parked) | Done: every pad lit its own LED, the center lit all blue, the buttons lit their colors, the rock groove played in headphones |

## M4 and M5 results (evening)

State of the Orba: stock 0.15.13, restored and verified after the tests.

### Firmware

`firmware/handpan` builds two test images with `make -C firmware/handpan`:

| Image | Does | Size |
| --- | --- | --- |
| `m4.bin` | the click (wood block, accent on beat 1) at 100 BPM for 40 s, volume 40, beat n flashes the LED of pad n | 5.8 KB |
| `m5.bin` | the rock groove at 100 BPM, volume 30, touched pad lights its LED, center all blue, buttons red / green / blue, 60 s | 6.4 KB |

Modules: `board` (startup, 216 MHz clock, stock pin levels, time, status block, `enter_dfu`), `leds`, `audio`
(SAI2 + DMA + amplifier), `drums` (modal synthesis, [ADR 0004](../adrs/0004-synthesized-drums.md)), `capsense`.
`tools/render_drums.c` renders the grooves on the Mac.
The structure, the rules and the gaps before a firmware for daily use: [architecture.md](../docs/architecture.md).

### Measured

| Run | Status block | What Frederik saw and heard |
| --- | --- | --- |
| M4 | 13.2 s (ended with Vol−), 9,905 audio blocks (750 a second, as expected), 22 beats, no I2C or DMA errors, PB4 high | the click in headphones, the beat LEDs |
| M5 1 | 60 s, 81,547 CapSense frames, no errors, all 9 pads seen | the groove, the center blue, each pad lit the LED one label lower |
| M5 2 | after the LED fix: touch order 1–9 and button order 1–3 as Frederik pressed them | each pad lit its own LED, the buttons lit their colors |

From these runs: logical pad 0–7 = labels 1–8, PB5 = Vol+, PC7 = Vol−, PB8 = Power, pad n lights LED 7 − n. The
details are in [hardware.md](../../hardware/hardware.md) (Pads, LED driver, Audio out).

### Still open

1. ~~**The speaker** (M4)~~: done. The rock groove played from the speaker at volume 30, and PB4 read low
   without headphones.
2. **The sound:** Frederik has not judged the click and the groove yet (`build/host/click.wav`, `rock.wav`, or on
   the Orba). The tuning is in `defs[]` in `firmware/handpan/drums.c`.
3. ~~**Audio load**~~ (done in PRD 0002 M6: 20 %): the longest audio interrupt took 132,000 cycles, 0.61 ms of the 1.33 ms block (46 %). It works,
   but there is little room for more voices. Likely causes: no D-cache and the voice state in SRAM1. Options: the
   voices in DTCM, skip silent voices.
4. ~~**CapSense rate**~~ (done in PRD 0002 M6: rising edge, 459 new frames a second): we read about 1,400 frames a second because PB12 stays high. The stock firmware reads on the
   rising edge. Check whether the frames are new, or read on the edge.

## Open questions

Questions 2–5 move to [PRD 0002](0002-learn-the-rest-of-the-hardware.md). Question 6 is answered by
[ADR 0004](../adrs/0004-synthesized-drums.md) (synthesis, proposed).

1. ~~Which board version does Frederik have?~~ HW 1 (serial `e`).
2. Which DAC is on HW 0/1 boards?
3. Is there an SWD header or pads on the board?
4. Which charger IC is it, and what must our firmware do to keep the battery safe? (PC2, PC3, PD2, PB9 and PA10 are
   the candidates.)
5. Is PB15 the power latch? The Orba stays on without it while USB is connected, and the power button turns it off
   while it is high.
6. For the acoustic sound: synthesis, samples from the W25Q40, or the untested upper internal flash?
7. ~~BOOT_ADD0 after an update?~~ Not needed: DFU entry is hardware (Vol+ pulls BOOT0 low).
