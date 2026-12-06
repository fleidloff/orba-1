# Reverse-engineering the Orba 1

How we learned what is in [hardware.md](hardware.md), what went wrong on the way, and the tools to do it again. The
same story for readers, with the measurements: [how-we-did-it.md](../../docs/how-we-did-it.md).
Research of [PRD 0001](../handpan/prds/0001-own-firmware-on-the-orba-1.md), M0–M3.

## The path, step by step

| Step | What we did | What it gave |
| --- | --- | --- |
| 1 | `system_profiler SPUSBHostDataType`, `ioreg` with the Orba plugged in | product ID 0x5740 (ST's example code), an STM32-style serial number, USB audio + CDC + MIDI |
| 2 | Searched the Orba desktop app binary for zip headers (`PK\x03\x04`) | the whole update package: STM32 hex, ESP32 images, CapSense `.cyacd`, release notes, flash tools (`tools/extract_stock_fw.py`) |
| 3 | Read the release notes | three chips, the PCM1748E on board "X10", charger logic in the STM32 |
| 4 | Parsed the hex | 64 KB at 0x08000000 plus 122 KB at 0x20010000 (code that runs from RAM) |
| 5 | Vol+ at power-on, `dfu-util -l` | ST's ROM DFU (0483:df11), the memory map |
| 6 | Read the option bytes over DFU | RDP level 0: everything readable and writable |
| 7 | Read all flash and OTP (read-only) | a backup; the first 64 KB match the hex byte for byte |
| 8 | Peripheral addresses in literal pools (Capstone) | which peripherals the code touches |
| 9 | Register tracker on the `HAL_GPIO_Init` calls (`tools/re/sim.py`) | the pin map with alternate functions |
| 10 | Ghidra headless, then `annotate.py` | readable C for 1,098 functions |
| 11 | Read the init functions | SAI2 audio, I2C3 LED driver, SPI devices by chip select, the board strap, clocks, battery |
| 12 | Identified chips by their commands | W25Q40 (ID 0x90 → 0xEF 0x12), LSM6DS3/DSL (WHO_AM_I), IS31FL3236 (register map) |
| 13 | Online photos of an opened Orba | the real MCU (STM32F730R8T6), connectors, buttons, battery, speaker, a likely SWD footprint |
| 14 | `dfu-util -U` with `:leave`, then serial command `e` | Frederik's board: HW 1 |
| 15 | Bring-up images v1–v3 | our code runs; buzz, LEDs, a clean way back to DFU, stock restored |

## Mistakes and corrections

Kept so we do not make them again.

1. **The chip, three times.** First guess from the stack pointer and the 64 KB image: STM32F730. Then DFU showed
   512 KB, and we switched to F722/F723. The photo showed STM32F730R8T6. **Lesson:** the ROM bootloader shows the
   family's memory map, not the part's. Trust the marking (or the flash-size register at 0x1FF07A22) over DFU.
2. **The boot address.** We read the HAL option-byte struct with the wrong field offsets and concluded "DFU entry
   is software, the Orba now boots DFU at every power-on". The next power cycle booted the stock firmware, which
   disproved it. **Lesson:** `OPTIONBYTE_BOOTADDR_0` is 0x10 and `OPTIONBYTE_BOOTADDR_1` is 0x20 in the F7 HAL. Check
   enum values in the HAL source, and test a claim on the device before building on it.
3. **v1 lit nothing.** It touched only the pins it needed. The LED driver (or its I2C pull-ups) depends on a pin
   that the stock firmware sets high at the start (PC14, PA10 or PB15). **Lesson:** start from the stock
   `MX_GPIO_Init` levels. They run on every stock boot, so they are known safe on this board.
4. **Timeouts in loop passes.** With I2C timing out, "20 s" became about 20 minutes. **Lesson:** every timeout
   counts real time (SysTick).
5. **The jump back into the ROM failed** twice. The ROM did not enumerate until we reset USB OTG FS, cleared the
   NVIC, set VTOR to the ROM and unmasked interrupts (`cpsie i`). **Lesson:** leave the CPU as a reset would.
6. **A power cycle with USB plugged in is not a power cycle.** The stock firmware stays on. Unplug USB first.
7. **The LED one pad off (M5).** We copied two stock tables (LED map, sensor groups) but missed a third step on
   the way: `FUN_0800AE3A` adds 1 before the LED table. **Lesson:** follow the whole call path from the input to
   the output, not only the tables. The test that found it: Frederik touched pad 1 and saw pad 8 light.
8. **Constants in Ghidra.** Marking flash read-only did not make the decompiler show literal-pool values.
   `annotate.py` replaces each `DAT_x` with its value and a name instead.

## What made it work

- **Read-only first.** Backups before any write: flash, option bytes, OTP, and the app's hex as a second copy.
- **One observable signal per test.** The buzz shows that the code runs. The LEDs show that I2C works. The status
  block (`tools/read_status.py`) shows the numbers. Each failure then points at one cause.
- **Copy the stock firmware's settings** (pins, clocks, SAI format, LED registers) instead of datasheet defaults.
- **Never write option bytes.** DFU entry is hardware (Vol+), so we never need to.

## Tools

Installed on Frederik's Mac (Homebrew): `dfu-util` 0.11, `arm-none-eabi-gcc` 16.2, Ghidra 12.2 with OpenJDK 25.
In the repo: `.venv/` with Capstone 5.

```bash
python3 tools/extract_stock_fw.py                                   # stock firmware into build/stock/
python3 -m venv .venv && .venv/bin/pip install capstone              # once
.venv/bin/python tools/re/image.py                                  # build/re/flash.bin, ram.bin
JAVA_HOME=$(brew --prefix openjdk@25)/libexec/openjdk.jdk/Contents/Home $(brew --prefix ghidra)/libexec/support/analyzeHeadless \
  build/re orba -import build/re/flash.bin -overwrite -processor "ARM:LE:32:Cortex" -loader BinaryLoader \
  -loader-baseAddr 0x08000000 -scriptPath tools/re/ghidra -preScript OrbaSetup.java "$PWD/build/re" \
  -postScript OrbaDump.java "$PWD/build/re"                         # ~2 min: build/re/decomp.c
.venv/bin/python tools/re/annotate.py                               # build/re/decomp_a.c
.venv/bin/python tools/re/show.py 0x0800b8e0                        # one function as Thumb assembly
.venv/bin/python tools/re/fn.py 20013f38                           # one decompiled function (address or regex)
python3 tools/read_status.py                                        # status block of our image, over DFU
```

- `tools/re/image.py`: loads the hex (flash and RAM code) and a Capstone disassembler that resolves literal pools.
- `tools/re/sim.py`: a straight-line register tracker. It recovers constant arguments of calls, such as the
  `GPIO_InitTypeDef` of each `HAL_GPIO_Init` call.
- `tools/re/ghidra/OrbaSetup.java`: adds the RAM code, RAM and peripheral blocks, Thumb mode, peripheral labels, and
  a function at every code pointer. The stock code calls through registers (`blx rN`, built with long calls), so
  Ghidra finds most functions only this way.
- `tools/re/ghidra/OrbaDump.java`: decompiles every function into one file.
- `tools/re/annotate.py`: replaces `DAT_x` with the value, a peripheral name, a function name or a string.
- To find a function in `decomp_a.c`: search for `// ==== <address>`.

## Stock function map (0.15.13)

Addresses as Ghidra names them (`FUN_<address>`). 0x08… is in internal flash, 0x2001… and 0x2002… are RAM code.

### Boot and system

| Address | Function |
| --- | --- |
| 0x0800B8E0 | Reset handler: copies .data (0x0800F068 → 0x20030000), clears .bss, calls 0x08000DC8, 0x0800C0A8, 0x08000720 |
| 0x08000720 | main (likely) |
| 0x080005E4 | SystemClock_Config: HSE 25 MHz, PLL 216 MHz, PLLI2S and PLLSAI |
| 0x0800B540 | early init: 0x08000B60 (power clock), HW strap, MX_GPIO_Init, 0x080002F0 and 0x08009238 (not decoded), W25Q40 device, ID check |
| 0x0800B580 | subsystem init: LEDs, battery, PCM1748E (HW 2), IMU, audio out, power; 0x20010384, 0x200145AC, 0x20011068, 0x08009188, 0x20015070 not decoded |
| 0x0800B6F0 | HW version from the PA3 strap |
| 0x08000374 | MX_GPIO_Init |
| 0x08007A9C | loads the RAM code from the W25Q40 (offset 0x2000, 128 KB), checks the CRC |
| 0x08007B40 | writes the RAM code into the W25Q40 (update, progress on the LEDs) |
| 0x08007EC8 | option bytes: BOOT_ADD1 = ROM (go to DFU) |
| 0x08007F20 | option bytes: BOOT_ADD0 = ROM, BOOT_ADD1 = flash (normal) |
| 0x08007F7C | go to DFU: 0x08007EC8, then 0x08007990 |
| 0x08007990 | NVIC_SystemReset |
| 0x08008A84 | serial command handler (`e`, `?`, `w`, `d`, `z`, …) |
| 0x080005D8 | Error_Handler |

### HAL and helpers

| Address | Function |
| --- | --- |
| 0x080019E4 | HAL_GPIO_Init |
| 0x08001BA0 | HAL_GPIO_DeInit |
| 0x08001CBC | HAL_GPIO_ReadPin |
| 0x08001CC8 | HAL_GPIO_WritePin |
| 0x0800134C | HAL_DMA_Init |
| 0x080011E8 | HAL_GetTick |
| 0x080011F4 | HAL_Delay |
| 0x0800C158 | memset |
| 0x0800C1BC | sprintf-like formatter |
| 0x08006738 | send text on the CDC serial port |
| 0x080092A4 | `del_spi`: set up an SPI device (chip select, buffers) |
| 0x0800943C | `del_spi`: transfer |

### Peripherals

| Address | Function |
| --- | --- |
| 0x0800089C | MX_SAI2_Init: SAI2 B, 48 kHz, format by HW version |
| 0x20013918 | SAI MspInit: pins, DMA2 stream 6 |
| 0x20013BBC | HAL_SAI_InitProtocol |
| 0x08000904, 0x0800095C | MX_SPI1_Init, MX_SPI3_Init |
| 0x080009B4 | SPI MspInit: pins, DMA |
| 0x20012900 | MX_I2C3_Init |
| 0x20012968 | I2C MspInit: pins, DMA1 stream 4 |
| 0x20012B2C | HAL_I2C_Master_Transmit |
| 0x20011B24 | LED register write (I2C 0x3C) |
| 0x20011C5C | LED driver init |
| 0x20011B54 | set one LED color in the buffer at 0x2000B480 |
| 0x20011CA0 | LED refresh: one register per call, then update |
| 0x08009D00 | W25Q40 device (CS PA15) |
| 0x0800A3E8 | W25Q40 ID check (0x90 → 0xEF 0x12) |
| 0x20010124 | IMU init (CS PA4) |
| 0x20010270 | IMU read: 12 bytes from 0x22 |
| 0x20010FDC, 0x2001101C | PCM1748E device (CS PB3), attenuation write |
| 0x20013F88 | CapSense SPI device (CS PB2): 100-byte buffers, speed index 3 |
| 0x20013F38 | CapSense read: if PB12 is high, send command 0 and clock 100 bytes |
| 0x20013E48 | CapSense frame parser (callback): 24 pad sensors + center, value − 10 |
| 0x20014064 | CapSense poll: on request (data ready) or every 50 ms |
| 0x200140E0 | `cap_enter_bootload` |
| 0x080091D0 | `del_spi`: set the SPI speed from a table (SPI1 0x0800DB24, SPI3 0x0800DB1F) |
| 0x08009310 | `del_spi`: chip select low (0 PA15, 1 PA4, 2 PB2, 3 PB3) |
| 0x080093C4 | `del_spi`: start the transfer (HAL_SPI_TransmitReceive_DMA, 0x080036D0) |
| 0x0800AE3A | pad n to LED index (n + 1) mod 8 |
| 0x20013F04 | CapSense reset pulse (PC4) |
| 0x080098DC | ESP32_Enable (PB13, PB14) |
| 0x2001510C | audio output init: PB4 sense, PB6 mute, PB7 amplifier power, TIM3 CH3 volume PWM on PC8 |
| 0x200150C8 | set volume 0..100 through the headphone or speaker table |
| 0x20014FF0 | mute (PB6 high) |
| 0x20015070 | unmute (PB6 low) when the mute timer (state offset 0x2DA) is 0 |
| 0x20015004, 0x20015018 | amplifier power off, on (PB7) |
| 0x200150AC | read PB4 (headphone sense, likely) |
| 0x2001502C | PB4 as input, or forced low |
| 0x08009154 | haptic motor stop (TIM3 CCR1 = 0, PC6 low) |
| 0x2002DCF8 | haptic pulse: CCR1 = 1000 + 20 × velocity on a pad hit, else 2047; off after 50 ms |
| 0x200220B8 | battery measurement at boot (ADC3, 50 samples), low-battery power-off |
| 0x20022230 | battery and charger task: filtered voltage, charge rule (PD2), low-battery counter |
| 0x2002204C | battery percent: 3.695 V = 0 %, 4.12 V = 100 % |
| 0x20022094 | external power: PC2 low and PB9 not high |
| 0x0800911C, 0x08009138 | PC2 low (external power), PC3 low (charging) |
| 0x08000220 | charger enable: PD2 = (arg != 1), so 1 = charge |
| 0x0800023C | charge allowed flag (0x20030785) |
| 0x20012EFC | USB state machine (every 2 s): unplugged, waiting, enumerated, power only |
| 0x080090CC | PD2 output pull-down, PC2 and PC3 inputs pull-up |
| 0x20012E68 | power init: PA9 input, PA10 output, PB9 output, ADC1 (PB0) and ADC2 (PB1) setup, then 0x20012E34 |
| 0x20012E34 | PB9 low, PA10 high, charge allowed |
| 0x200134A8, 0x20013524, 0x20012FBC | ADC1 channel 8, ADC2 channel 9 init, ADC MspInit (never read in 0.15.13) |
| 0x200111BC | low-battery animation: 5 s of red blinking, amplifier off |
| 0x20021110 | main loop scheduler (timed slots; auto power-off after 600,000 ms idle) |
| 0x2002CD2C | power button: held more than 40 calls, power-off mode 1 |
| 0x0800834C | after a firmware update: 5 s, then PB15 low |
| 0x2002CB18 | del_ui_updateButtonState: PB5, PC7, PB8 |
| 0x20014E04 | the fourth "button" (a sensor value with hysteresis) |
| 0x2002CB90 | power-off (mode, ms): motor stop, mute, amplifier off, LED fade, PB15 low; mode 1 can be cancelled by a press |

## Still unknown

- The DAC on HW 0/1 boards, the charger IC (bq2407x-like?), the amplifier part, and the meaning of PB9, PA10
  (charger current setting?), PC14, PC15.
- What sets the overtemperature flag (state offset 0x1A3B); in 0.15.13 nothing does.
- Whether PB4 high really means "headphones plugged in".
- What bytes 50–99 of a CapSense frame carry, and the CapSense commands other than 0 (bootloader).
- The W25Q40 layout beyond the RAM code.
- Whether the upper internal flash above sector 4 works. Sector 4 (0x08010000, 64 KB) passed (PRD 0025 M1).
