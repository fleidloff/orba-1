# Experiment PRD 0004: USB audio to a speaker

- Status: idea
- Owner: Frederik
- Builds on: the audio engine of [PRD 0003](../prds/0003-handpan-with-9-notes.md) (48 kHz, one mono mix), the
  USB-C port (USB OTG FS on PA11 / PA12, VBUS sense on PA9, hardware.md), funky-monkey-1 (its USB host plays into a
  JBL Go 5, its experiment PRD 0019)
- Would touch (first guess): `firmware/handpan` (a USB host, a USB audio class output, a setting to turn it on), `spec/hardware/hardware.md`

## Problem

The Orba's speaker is small. Frederik wants to play the handpan through his JBL Go 5. Bluetooth adds too much
latency for an instrument, so the sound must go over the USB-C cable.

## Goal

1. With a setting on, the Orba's USB-C port is the host of one USB audio speaker (the JBL Go 5), and the mix plays
   there instead of the internal speaker.
2. The touch-to-sound time stays under 10 ms plus the speaker's own delay (PRD 0003, F2).
3. Without the setting, the Orba is a USB device as today. The way back to stock (ROM DFU) always works.

## Feasibility

What we know:

- The STM32F730 has a USB OTG full-speed controller with host mode. On the Orba it goes to the USB-C port.
- funky-monkey-1 plays into the Go 5 at full speed, USB audio class, 44.1 kHz 16 bit. Frederik: on the FM-1 the Go 5
  works without 5 V on VBUS from the FM-1, so the Orba likely needs no hub either.
- ROM DFU does not depend on our firmware, so a USB host mode cannot cut the way back to stock.

What we must try first:

1. Read the stock code for anything on PA11 / PA12 / PA9 that blocks host mode, and look for a VBUS or CC part on
   the board (photo, hardware.md).
2. A probe image: OTG FS in host mode, detect a connect, read the device descriptor of the Go 5, log it in the status
   block. No audio yet.
3. Then one isochronous OUT stream at the rate the Go 5 offers (44.1 or 48 kHz): a test tone, then the handpan mix.

How we find out: the status block shows the descriptor, the chosen format and the stream errors; Frederik listens.

## Options considered

- **USB host, audio class (chosen to try):** low latency, one cable. Against: a host stack and an isochronous stream
  cost flash, RAM and CPU (about 34 KB of flash free, the audio interrupt at about 20 % today).
- **Bluetooth (A2DP) through the ESP32:** no cable. Against: 100–200 ms latency, and our firmware runs on the STM32
  only ([ADR 0001](../adrs/0001-own-firmware-on-the-stm32-only.md)). Not taken.
- **The 3.5 mm headphone jack into the speaker's line input:** works today, if the speaker has an input. The Go 5 has
  none.

## Risks

- funky-monkey-1's `usb_host.c` is GPL-3.0: a reference to read, not code to copy without a license decision.
- The 44.1 kHz of the Go 5 against our 48 kHz engine: a resampler, or the engine at 44.1 kHz.
- Clock drift between the Orba and the speaker: the stream needs feedback or a small rate adjustment.
- While the port is a host, the Orba does not charge from it.

## Open questions

1. Does the Orba's port see the Go 5 without a hub, as the FM-1 does?
2. Does the Go 5 accept 48 kHz, or only 44.1 kHz?
3. Where does the setting live: a setup mode gesture, or always on when a speaker is connected?
