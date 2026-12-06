# 0002: Bare-metal C without ST's HAL

- Status: proposed
- Related: [firmware/shared/board.c](../../../firmware/shared/board.c)

## Context

The STM32F730R8 has 64 KB of specified flash. The stock firmware uses ST's HAL and needs 186 KB, so it loads most
of its code from the W25Q40 into RAM. Our firmware needs audio (SAI2 + DMA), I2C, SPI, GPIO, a timer and later USB.
The register settings are known from the stock code.

## Decision

We write register-level C with our own small definitions, no HAL, no CMSIS, no libc (`-nostdlib`), and build with
arm-none-eabi-gcc from Homebrew. The code fits in internal flash.

## Options considered

- **Registers, no HAL (chosen):** small (the bring-up image is 1.5 KB), every register write is visible, and the
  values come straight from the stock disassembly.
- **ST HAL and CMSIS:** familiar APIs, but large, and the code would again need the W25Q40 and a loader.
- **libopencm3 or another library:** smaller than the HAL, but a dependency for a handful of peripherals.

## Consequences

- USB (for MIDI or a serial console later) is the largest piece we write ourselves, or we decide on a small USB
  stack then.
- Each peripheral needs its register map from RM0431. We take the values from the stock code.
