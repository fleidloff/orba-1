# orba-1: our own firmware for the Artiphon Orba 1

The Artiphon Orba 1 is a small handheld synthesizer with 8 touch pads, a center pad, a motion sensor and a speaker.
Artiphon ended support for it in 2025. This project replaces its main firmware with our own: the Orba becomes a
9-note handpan, with a band (drums and bass), hand drums, drones and natural ambience. Only the main chip (STM32F730)
gets new code. The Bluetooth chip (ESP32) and the pad chip (Cypress CapSense) keep their stock firmware.

Listen: [docs/orba-sample.m4a](docs/orba-sample.m4a) (35 s, rendered on a computer from the firmware code, mixed as
on the Orba: the handpan alone, then with drums and a tanpura drone, then with the busiest drums and bass).

> [!WARNING]
> **This project is experimental. Everything you do with it is at your own risk.**
> You flash the main chip of your Orba. A mistake can make the Orba unusable. There is no warranty of any kind.
> This project is not affiliated with, or endorsed by, Artiphon.

## Status

| Works | Not done |
| --- | --- |
| 9 handpan notes, 8 scales from bright to dark, roots from D2 to D5, chords | Bluetooth MIDI (the ESP32 is not used) |
| 5 handpan sounds and 3 hand drums | USB MIDI |
| A band: drums and bass that vary every bar | The Orba app and its presets |
| 4 drones and natural ambience sounds | The stock looper and the stock instruments |
| A tak from below, a rain stick when you turn the Orba over | |
| Power, auto-off, battery gauge, saved settings, safe charging (also while off) | |
| USB audio in: play along with music from a phone or a computer | |

**Tested on HW version 1 only.** The board has 3 versions (0, 1, 2), with different audio chips. Our firmware sets
up the audio for HW 1. On HW 0 or 2 it can be silent or noisy. The quick start shows how to read your version.

Tested on macOS on Apple silicon. Linux will likely work with the same tools. It is not tested.

## Quick start

### What you need

- An Orba 1 and a USB cable.
- A Mac with [Homebrew](https://brew.sh).
- `dfu-util`, to read and write the flash:

```bash
brew install dfu-util
```

- To build the firmware yourself, also the ARM compiler and Python 3:

```bash
brew install arm-none-eabi-gcc arm-none-eabi-binutils python
```

- This repository:

```bash
git clone https://github.com/fleidloff/orba-custom-fw.git
```

```bash
cd orba-custom-fw
```

### 1. Read your HW version (stock firmware)

Turn the Orba on with the stock firmware and connect it over USB. Open its serial port:

```bash
screen /dev/cu.usbmodem*
```

Type `e`. The Orba answers `Detected HW Version: 1`. Quit `screen` with Ctrl-A, then K, then Y.

Type only `e`. Never type `?` or `w`: they write to memory that you cannot easily restore (see the rules below).
If the answer is not `1`, stop here. Our firmware is not tested on your board.

### 2. Put the Orba in DFU mode

DFU mode is the chip's own update mode, built into its ROM. It works with any firmware in flash.

1. Unplug USB. Turn the Orba off.
2. Connect USB.
3. Hold Vol+. Press power. Keep Vol+ held for about 2 s.

The pads stay dark. Check that the Mac sees the Orba:

```bash
dfu-util -l
```

You see a line with `[0483:df11]` and `@Internal Flash`.

### 3. Back up your flash

**No backup, no flash.** This backup is your only way back to the stock firmware. Read the first 64 KB of the flash
twice and compare:

```bash
mkdir -p build/device
```

```bash
dfu-util -a 0 -s 0x08000000:65536 -U build/device/stock_flash64.bin
```

```bash
dfu-util -a 0 -s 0x08000000:65536 -U build/device/stock_flash64_check.bin
```

```bash
cmp build/device/stock_flash64.bin build/device/stock_flash64_check.bin && echo "backup OK"
```

If a read fails, or `cmp` finds a difference, stop. Copy `build/device/stock_flash64.bin` to a safe place outside the
repository too. `build/` is git-ignored and can be deleted.

### 4. Get the firmware

**Released binary:** no release yet. When there is one, it is `release/orba.bin`. A release can be older than
`main`.

**Built from source:**

```bash
make -C firmware/handpan
```

The daily firmware is `build/fw/orba.bin`.

### 5. Flash and play

The Orba is still in DFU mode. Read the [rules](#rules-that-keep-your-orba-safe) first, then flash:

```bash
dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin
```

The Orba starts at once. First steps:

- Tap the 8 pads: they are the notes of the handpan. Tap "A" (the center): the low root note, the "ding".
- Vol+ and Vol− set the volume.
- Hold "A" until its note stops, then tap pad 1: the drums start, and the drum menu opens. Tap "A" to close the
  menu. The manual tells how to pick a pattern and how to stop the drums.
- Press Vol+ and Vol− together: the battery gauge.
- Press power to turn the Orba off. It saves your settings.
- To charge, connect USB. The Orba charges while it is on and while it is off.

Everything else is in the [manual](docs/manual.md).

## Back to stock

Your Orba is as before after these steps. The settings of our firmware stay in flash sector 4, which the stock
firmware does not use as far as we know.

1. Put the Orba in DFU mode (step 2 of the quick start).
2. Write your backup:

```bash
dfu-util -a 0 -s 0x08000000 -D build/device/stock_flash64.bin
```

3. Read it back and compare:

```bash
dfu-util -a 0 -s 0x08000000:65536 -U build/device/restore_check.bin
```

```bash
cmp build/device/stock_flash64.bin build/device/restore_check.bin && echo "restore OK"
```

4. Start the stock firmware. This command reads 4 bytes and then leaves DFU mode. It writes nothing:

```bash
dfu-util -a 0 -s 0x08000000:4:leave -U build/device/leave.bin
```

The stock firmware keeps most of its code on a second flash chip on the board. Our firmware never writes to that
chip, so the 64 KB backup is enough.

## Rules that keep your Orba safe

- **Never write the option bytes** (`dfu-util -a 1`). A wrong write can lock the chip for good. DFU mode is
  hardware (Vol+ at power-on), so you never need them.
- **Never send `?` or `w`** on the stock serial port. `?` writes the option bytes, `w` writes the second flash chip.
- **Keep the charger rule.** Our firmware turns the charger on only while it watches the battery voltage, with the
  thresholds of the stock firmware. If you change the firmware, keep this rule
  ([ADR 0005](spec/handpan/adrs/0005-charger-off-unless-the-stock-rule-runs.md)).
- **Unplug USB for a real power cycle.** With USB connected, the stock firmware stays on when you turn it "off".

## Learn more

- [Manual](docs/manual.md): every pad, menu and gesture of the firmware.
- [How we did it](docs/how-we-did-it.md): how we found out how the Orba works, the mistakes we made, and the
  measurements that surprised us.
- [Development guide](docs/development.md): build, test on the computer, test on the Orba, and add a feature.

## The repository

| Folder | Holds |
| --- | --- |
| `firmware/handpan/` | the firmware, in C, without a vendor library |
| `firmware/looper/` | a second firmware: a looper (in development) |
| `firmware/shared/` | the drivers and modules both firmwares use (startup, audio out, power, touch, pads, motion, LEDs) |
| `tools/` | host checks and renderers (WAVs from the firmware code), the status reader, the stock extractor |
| `tools/re/` | the reverse-engineering tools (Capstone, Ghidra scripts) |
| `spec/handpan/` | what the firmware does (PRDs), the decisions (ADRs), and the architecture reference |
| `spec/looper/` | the same for the looper |
| `spec/hardware/` | the hardware reference and the reverse-engineering notes |
| `docs/` | the guides for players and developers |
| `release/` | the released `orba.bin` (when there is a release) |
| `build/` | everything built or read from the Orba (git-ignored) |

**Artiphon's firmware is never in this repository.** To study the stock firmware, extract it from your own copy of
the Orba app (`python3 tools/extract_stock_fw.py`, it reads `/Applications/Orba.app`).

## License

[MIT](LICENSE).
