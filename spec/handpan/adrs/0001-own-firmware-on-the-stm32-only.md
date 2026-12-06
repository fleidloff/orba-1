# 0001: Own firmware on the STM32 only

- Status: proposed
- Related: [PRD 0001](../prds/0001-own-firmware-on-the-orba-1.md), [hardware.md](../../hardware/hardware.md)

## Context

The Orba 1 has three programmable chips: the STM32F730 (USB, audio, power), a Cypress CapSense chip (the pads) and
an ESP32-SOLO-1 (Bluetooth MIDI). Artiphon's firmware for all three is in `build/stock/`. Replacing each chip's
firmware costs a separate toolchain, flash path and risk. The metronome needs audio, pads, LEDs, buttons and
power, but no Bluetooth.

## Decision

We write our own firmware for the STM32 only. The CapSense chip keeps its stock firmware, and our firmware reads
the pads from it over SPI1. The ESP32 stays in reset (PB13 low).

## Options considered

- **STM32 only (chosen):** one toolchain, one flash path (ROM DFU), and the stock pad detection keeps working.
- **All three chips:** full control of pad sensing and Bluetooth, but three times the work and risk, and nothing
  the metronome needs.
- **Stock firmware, driven over SysEx (holofermes/orba-protocol):** fast, but the sound stays Artiphon's synth.

## Consequences

- We must decode the CapSense protocol on SPI1 from the stock code.
- No Bluetooth until a later decision.
- The ESP32 and CapSense flash stay untouched, so they need no backup and no restore.
