# Orba 1 hardware

What we know about Frederik's Orba 1, and from where. "Measured" means read from his device. "Stock" means read
from Artiphon's firmware 0.15.13 (disassembly, M1). "Photo" means seen on photos of an opened Orba 1 found online
(another unit, main board "DeLorean X9", 2021). "Likely" means the code fits, but nothing confirms it yet.

## Chips

| Chip | Bus | Job | Source |
| --- | --- | --- | --- |
| STM32F730R8T6, Cortex-M7, 64 KB flash (see below), 256 KB RAM, LQFP64 | | USB, audio engine, looper, MIDI, power | photo (marking); DFU and pins agree |
| Winbond W25Q40, 512 KB SPI NOR flash | SPI3, CS PA15 | the 122 KB of RAM code, presets | stock (ID command 0x90 expects 0xEF 0x12) |
| ST LSM6DS3 or LSM6DSL, 6-axis IMU | SPI3, CS PA4 | tilt and shake | stock (WHO_AM_I 0x69 or 0x6A; strings `imu_min_tilt`) |
| PCM1748E DAC, only on HW version 2 ("X10") | SAI2 B for audio, SPI3 CS PB3 for control | audio out | stock (0.15.10 notes, register 16/17 writes) |
| Unknown DAC on HW version 0 and 1 | SAI2 B | audio out | stock |
| ISSI IS31FL3236 LED driver (or compatible), 7-bit address 0x3C | I2C3 | 8 RGB LEDs, one per pad | measured: our image lit the pads with this register map |
| Cypress CY8C (PSoC CapSense) | SPI1, CS PB2 | the pads | stock (`cy8c_capsense.c`, `.cyacd`) |
| ESP32-SOLO-1 module (single core), 2 MB flash | USART3, EN PB13, boot PB14 | Bluetooth MIDI only | photo; stock (`esp32_solo.c`) |

The markings of the DAC, the LED driver, the charger and the amplifier are too small on the photos.

### 64 KB flash, not 512 KB

The STM32F730 is the value line of the F72x/F73x die. ST specifies its flash at 64 KB. The ROM bootloader shows
the memory map of the whole family (512 KB), and the upper 448 KB read back as erased. That flash may work, but ST
does not test or guarantee it. This explains the stock design: 64 KB of code in flash, the rest loaded from the
W25Q40 into RAM.

Sector 4 (64 KB at 0x08010000) works on Frederik's Orba (PRD 0025 M1): see Settings in sector 4. Our
settings live there since then; code stays in sectors 0–3 ([ADR 0011](../handpan/adrs/0011-settings-in-flash-sector-4.md)).
Sector 5 (128 KB at 0x08020000) works too ([looper PRD 0001](../looper/prds/0001-looper.md) M0): see Sector 5. Sectors 6 and 7 are
not tested.

## Board (photo)

- **Main board, back:** "Main PCB DeLorean X9", © 2021. J4 battery, J6 speaker, J5 motor, J2 3.5 mm headphone
  jack, USB-C. S1 power, S2 volume up, S3 volume down.
- **Headers:** P2 "BT UART" (6 pins, the ESP32 UART). P1 "Touch" (6 pins, likely the CapSense programming port).
  P3, a footprint with 2 × 5 pads and locating holes: it looks like a Tag-Connect TC2050, the usual 10-pin Cortex
  debug (SWD) footprint. Not confirmed.
- **Main board, front:** the STM32 in the middle, the ESP32-SOLO-1 module, 8 RGB LEDs (D4_LED1..8, four resistors
  each), the SPI flash, two 2.2 µH inductors (switching regulators), several small QFN chips.
- **Touch board:** a CapSense chip in a 48-pin TQFP on the back. The pad electrodes carry the PSoC pin names
  (P0.1, P0.2, P1.1–P1.7, P2.0–P2.7, P3.0–P3.7, P4.3): 8 pads, each split into several sensor fingers.
- **Top cap labels:** 1 DRUM, 2 BASS, 3 CHORD, 4 LEAD, 5 (unreadable), 6 REC, 7 BPM, 8 OCT.
- **Battery:** LiPo "KNE 524048P", 3.7 V, 1250 mAh, 4.625 Wh, made 2021-04-19.
- **Speaker:** 4 Ω, 3 W. **Haptics:** a coin vibration motor in the bottom shell.

## Pin map (stock 0.15.13)

From the `HAL_GPIO_Init` calls and the alternate functions (AF) of the STM32F730 datasheet.

| Pin | Use | Confidence |
| --- | --- | --- |
| PA0, PA1, PA2, PC0 | SAI2 block B: SD (AF10), MCLK (AF10), SCK (AF8), FS (AF8) | stock |
| PA3 | board version strap, read with pull-up and pull-down at boot (see below). HW 0 then uses it as an output | stock |
| PA4 | IMU chip select (SPI3) | stock |
| PA5, PA6, PA7 | SPI1 SCK, MISO, MOSI (AF5): CapSense | stock |
| PA8, PC9 | I2C3 SCL, SDA (AF4, open drain, pull-up): LED driver | stock |
| PA9 | input, no pull (`0x20012E68`); never read by the stock code. High with USB, low without, but **not a USB power sense once our USB device is on the bus**: with no cable, the D+ pull-up holds the USB power line at about 2.7 V (likely through the port's protection diode) and PA9 stays high for minutes (PRD 0025 tests 3c, 3d). We set a pull-down: it drains the line when we leave the bus | measured |
| PA10 | output high, pull-up (`0x20012E34`); never changed | unknown (charger current setting?) |
| PA11, PA12 | USB FS D−, D+ (AF10) | stock |
| PA15 | external flash chip select (SPI3) | stock |
| PB0, PB1, PC1 | analog in. PC1 is ADC3 channel 11, the battery (see below). PB0 (ADC1 ch 8), PB1 (ADC2 ch 9) are set up, but 0.15.13 never reads them. PB1 is the **USB-C CC line** (PRD 0025 test 3c): 1.68 V on the Mac's own port (3 A offered), 0.42 V on Frederik's phone (default USB power), 0.45 V on a USB-A to USB-C cable (its 56 kΩ), below 0.05 V with no cable; while a USB-C port searches for a partner, it flips between 1.68 V and 0 V. PB0 0–3 with USB, 18 without: unknown. Neither looks like a thermistor | stock, measured |
| PB2 | CapSense chip select (SPI1), low during a frame | measured (M5) |
| PB3 | PCM1748E chip select (SPI3), on HW 2 only | stock |
| PB4 | headphone sense, read every 100 ms; high selects the headphone volume table. Stock can also force it low (`FUN_2001502C`) | measured: high with headphones plugged, low without |
| PB5, PC7, PB8 | buttons, active low: **PB5 = Vol+, PC7 = Vol−, PB8 = Power**. The fourth stock "button" is the center sensor | measured (M5) |
| PB6 | amplifier mute: high = muted, low = playing | stock (`FUN_20014FF0`, `FUN_20015070`) |
| PB7 | amplifier power: high = on, low on power-off | stock |
| PB9 | output low, pull-down (`0x20012E34`); read back in the USB test (`0x20012ED8`): high counts as "no USB" | unknown (charger current setting?) |
| PB10, PB11 | USART3 TX, RX (AF7): ESP32 | stock |
| PB12 | CapSense data ready (high = a frame can be read) | measured (M5) |
| PB13 | ESP32 enable (`ESP32_Enable`) | stock |
| PB14 | ESP32 boot strap: low for programming mode | likely |
| PB15 | power latch: high in the main init (`0x200223F4`), low in every stock power-off (`0x2002CB90`, `0x0800834C`). The power button still turns the Orba off while it is high | stock |
| PC2 | input, pull-up. Low = external (USB) power (`0x0800911C`, `0x20022094`) | stock |
| PC3 | input, pull-up. Low = charging (`0x08009138`; the battery LEDs use it) | likely |
| PC4 | CapSense reset, open drain: 10 ms low, then 100 ms; `capsense_init` then drops the frames of 500 ms more (a false touch after the start) | measured (M5, PRD 0003 M2) |
| PC6 | TIM3 channel 1 PWM (AF2) at 26 kHz: haptic motor (J5). Stock: a pad hit drives CCR1 = 1000 + 20 × velocity (of 2047) for 50 ms (`0x2002DCF8`). Measured (M7): Frederik first feels it at 20 % duty; 30 %, 65 % and 100 % feel clearly different; the shortest pulse he feels at 100 % is 30 ms | measured |
| PC8 | analog volume: TIM3 channel 3 PWM (AF2), about 26 kHz, duty from the volume tables | stock ("Volume set to %u / %lu counts" prints CCR3) |
| PC10, PC11, PC12 | SPI3 SCK, MISO, MOSI (AF6): flash, IMU, PCM1748E | stock |
| PC13 | set high once before the first battery measurement, never low again | likely battery divider enable |
| PC14, PC15 | outputs, high at start. PC15 goes high after the LED init | unknown |
| PD2 | charger enable, active low: `0x08000220(1)` drives it low to charge, `(0)` high to stop. Output with pull-down | stock |

### Board versions

At boot the firmware reads PA3 twice, first with the pull-up on and then with the pull-down on:

| PA3 with pull-up / pull-down | HW version | Audio format on SAI2 B |
| --- | --- | --- |
| high / low (floating) | 0 | 16-bit, LSB-justified |
| low / low (tied low) | 1 | 16-bit extended, MSB-justified |
| high / high (tied high) | 2 ("X10", PCM1748E) | 16-bit extended, MSB-justified, then attenuation 0xFB in registers 16 and 17 over SPI3 |

Serial command `e` prints "Detected HW Version: %u". **Frederik's Orba is HW 1** (measured), so it
has the non-PCM1748E DAC with MSB-justified audio. On HW 1 the SAI init also sets handle offset 0x54 to 1: that
is `FirstBitOffset`, so the data starts one bit clock after the frame edge. The photographed board is an X9 and so
is HW 0 or 1.

### Audio out (stock, HW 1)

Decoded from stock (`MX_SAI2_Init` 0x0800089C, `HAL_SAI_InitProtocol` 0x20013BBC, SAI MspInit 0x20013918).
The struct layout was checked against the stock values (`OutputDrive` 0x2000 at offset 0x10, 48000 at 0x1C).

- **Clock:** PLLI2S N 430, Q 5, DIVQ 7 from the 1 MHz PLL input: 12.29 MHz, 256 × 48 kHz. DCKCFGR1 SAI2SEL = 01
  (PLLI2S). MCKDIV 0, NODIV 0.
- **SAI2 block B registers:** CR1 = master transmit, DS 16 bit, OUTDRIV; CR2 = 0; FRCR = FRL 63, FSALL 31, FSDEF
  (channel), FSPOL (active high), FSOFF 0; SLOTR = FBOFF 1, SLOTSZ 32 bit, 2 slots, SLOTEN 0x3.
- **DMA:** DMA2 stream 6, channel 3, memory to peripheral, 16 bit on both sides, circular, very high priority,
  direct mode. The data register is 0x40015C40.
- **Amplifier sequence:** PB4 input, PB6 high (muted), PB7 high (on), TIM3 PSC 1, ARR 2047, CH3 PWM mode 1, volume
  60 (`FUN_200150C8(60)`). At the end of the boot `FUN_20015070` unmutes (PB6 low) when the mute timer is 0.
- **Our firmware plays through this path** (M4, M5): the click and the rock groove were heard in headphones,
  with no DMA errors. The rock groove at volume 30 played from the speaker (`probe_pads`).
- **Volume** (`FUN_200150C8`, 0..100): with PB4 high CCR3 = headphone table[v / 5], else speaker table[v × 154 >> 10].
  - Headphones (0x0800DA2C): 0, 32, 101, 128, 155, 183, 210, 239, 299, 328, 355, 409, 436, 523, 580, 638, 696, 754,
    813, 902, 992.
  - Speaker (0x0800DA56): 0, 183, 210, 239, 268, 327, 354, 436, 580, 724, 902, 1051, 1234, 1390, 1547, 1611.
  - Default volume 50 (state offset 0x2C0).

### Clocks

- HSE crystal 25 MHz. PLLM 25, PLLN 432, PLLP 2: SYSCLK 216 MHz with overdrive, flash latency 7.
- AHB /1, APB1 /4 (54 MHz), APB2 /2 (108 MHz).
- USB 48 MHz from PLLSAI P. SAI2 from PLLI2S (N 430). SAI2 B runs at 48 kHz, stereo, master transmit, with
  DMA2 stream 6 (circular, half-words).
- SPI1: mode 3, 8 bit, APB2 /32 (3.4 MHz). SPI3: mode 3, 8 bit, APB1 /2 (27 MHz).

### Power and charger (stock 0.15.13, decoded)

[PRD 0002](../handpan/prds/0002-learn-the-rest-of-the-hardware.md) M1. Not yet measured on the Orba: `probe_power` (M2–M4)
checks it.

**Lines.** The charger IC is not identified. Its lines are PD2 (enable, active low), PC2 (external power, active
low) and PC3 (charging, active low). PA10 (high) and PB9 (low) are two more outputs that the stock code sets once
and never changes. A TI bq2407x-style charger (CE, PGOOD, CHG, EN1, EN2) would fit all five lines. This is a guess:
nobody has read the marking.

**Battery voltage** (`0x200220B8` at boot, `0x20022230` later):

- PC13 high (divider on), 3 ms. ADC3 channel 11 (PC1), 12 bit, PCLK2 / 6, 3 cycles sampling.
- At boot: 50 samples, volts = average × 0.0016125 (a 1:2 divider at 3.3 V).
- Later: one sample per call. Above 3.695 V the new value moves the old one half-way (a filter); below, it replaces
  it.
- Percent (`0x2002204C`): 3.695 V = 0 %, 4.12 V = 100 %, linear; it changes only by more than 2 points.

**External power** (`0x20022094`): PC2 low and PB9 not high. A state machine (`0x20012EFC`, every 2 s) waits for USB
enumeration; after about 8 s without enumeration it treats USB as a power-only charger. Only then is charging
allowed (`0x0800023C(1)`); unplugging forbids it.

**Charge rule** (`0x20022230`, from the main loop):

| Condition | Action |
| --- | --- |
| no external power, or battery ≥ 4.12 V | PD2 high: charger off |
| external power, battery < 3.92 V, and the last start is more than 5 minutes ago (or none since the plug-in) | PD2 low: charger on |
| between 3.92 V and 4.12 V | no change |

- The 4.12 V stop is measured while the charge current flows, so the cell rests lower. Stock keeps the cell below
  full on purpose.
- The overtemperature flag (state offset 0x1A3B) blocks the charger writes, but no code in 0.15.13 sets it. The
  0.15.11 notes say the overtemp logic "could be inadvertently triggered"; it looks disabled. PB0 and PB1 (likely
  the thermistor inputs) are set up but never read.
- Without firmware (reset, ROM DFU) PD2 floats. What the charger then does is not known. With the Orba off (no power
  on the STM32) it charges: see the measurements below.

**Low battery:**

- At boot: below 3.695 V without external power, 5 s of red blinking (`0x200111BC`), then off at once.
- Running: each call adds 3 to a counter while below 3.695 V without external power, else subtracts 1. Above 30,
  the power-off starts (about 11 calls in a row).

**Power off** (`0x2002CB90(mode, ms)`): stops the haptic motor, mutes (PB6 high), amplifier off (PB7 low), an LED
fade, then PB15 low. In mode 1 (low battery, idle, power button) a new press on the power button during the `ms`
fade cancels it. Triggers: the power button held for more than 40 calls of the UI task (`0x2002CD2C`), 10 minutes
without play on battery (`0x20021110`, 600,000 ms), low battery, the end of a firmware update (`0x0800834C`).

**Measured (`probe_power`, PRD 0002 M2–M4, with USB plugged and unplugged by hand):**

- PC2 follows USB at once: low with USB, high without.
- On plug-in with the battery below 3.92 V, the rule drives PD2 low, and PC3 goes low (charging) within 2 s.
- PD2 high stops the charge: PC3 goes high at once, with USB still in.
- On unplug, the rule drives PD2 high and PC3 goes high.
- **PB15 low turns the Orba off, also with USB plugged in, with the charger on or off** (three runs; the RAM was
  lost each time). This contradicts the PRD 0001 note below that the stock "off" keeps running on USB. Likely: PB15
  driven low overrides the USB supply, while a floating PB15 (reset, ROM DFU) lets USB keep the Orba on.
- Log of 192 s (on USB, 1 min unplugged, on USB with the charger held off): the battery read 3.86–3.89 V at rest
  and 3.91 V while charging. (These readings used 3 cycles of sampling and are about 7 % low: see the battery reading
  below.) After the re-plug the charger started at once (the 0.15.13 fix). With the charger held
  off on USB the voltage fell from 3.894 to 3.890 V in 55 s, as on battery: too short to prove that USB does not
  power the board, but it fits.
- **The firmware sees the power button (PB8) before the hardware cuts the power** (PRD 0004 test 1):
  `orba` faded the sound and the LEDs for 0.3 s, saved the settings, then turned off with PB15.
- **The battery charges while the Orba is off on USB** (Frederik, daily use). The STM32 has no power
  then (PB15 low), so the stock rule does not run: the charger IC charges on its own and, likely, stops with its own
  end of charge (as seen before PRD 0015). The first try (a power bank that turned off at once) proved
  nothing, because the cell was full.
- **The battery reading needs a long sampling time** (PRD 0015). PC1 read with 3 cycles of sampling (as
  stock sets it) gave 3.84–3.92 V for a full cell; with 480 cycles on ADC1 it gave 4.17–4.20 V, and stock's gauge
  showed 8 of 8. VDDA from VREFINT (`VREFINT_CAL` at 0x1FF07A2A, measured at 3.3 V) is 3.282 V, so the fixed scale
  0.0016125 V per count is right within 0.5 %. The divider on PC1 has a high impedance. With 480 cycles and 16
  samples the readings over 41 s spread by 23 mV; one reading takes about 0.44 ms. Why stock reads right with 3
  cycles is not known.

**Our firmware** (`firmware/shared/power.c`) copies these rules, but reads PC1 on ADC1 with 480 cycles (PRD 0015). `board_init` sets PD2 high (charger off) and keeps it
there until an image runs `power_task`. Our first images left PD2 low, so the charger was enabled
during every test run and in the DFU sessions after it.

### External flash (W25Q40)

- Offset 0x2000: the RAM code, 128 KB window, with a CRC. At boot the flash code reads it into 0x20010000, checks
  the CRC and runs it.
- An update writes the RAM code through DFU into SRAM. The flash code then stores it in the W25Q40 ("Forcing RAM
  Write to flash...").
- The rest of the layout (presets, settings) is not mapped yet. The DFU backup does not cover this chip.

### LED driver (IS31FL3236 register map, measured)

I2C3 at 100 kHz (our image) or the stock timing 0x20404768 at 54 MHz. Every write is two bytes: register, value.

| Register | Value | Meaning |
| --- | --- | --- |
| 0x4F | 0 | reset |
| 0x00 | 1 | normal operation (0 = software shutdown) |
| 0x4A | 0 | global enable |
| 0x4B | 1 | PWM frequency 22 kHz |
| 0x2A–0x41 | 7 | channel control: on, current Imax/4 (as stock) |
| 0x05–0x1C | 0–255 | PWM of the 24 channels: 8 LEDs × 3 colors |
| 0x25 | 0 | update: the new PWM values take effect |

- The stock code keeps 24 bytes at 0x2000B480 and sends them one register at a time. LED n uses channels 3n to
  3n+2.
- **Pad n (0–7 = label 1–8) lights physical LED 7 − n** (measured, M5). The stock code gets there in two steps:
  `FUN_0800AE3A` maps n to (n + 1) mod 8, then table 0x0800DC26 {0, 7, 6, 5, 4, 3, 2, 1} maps to the physical LED.
  Color order (0x0800DC2E): RGB on all 8.
- Stock color table (R, G, B at 0x0800DBF9, 0x0800DC08, 0x0800DC17), 15 colors: red, green, blue, (255,150,230),
  (128,128,128), off, (255,96,208), (255,0,127), (80,208,255), (96,255,128), (0,255,127), (255,224,32),
  (255,51,0), (255,128,96), (255,208,160).
- PC15 goes high after the LED setup (stock does this; our image too). Its job is unknown.

### Pads (CapSense, measured on the Orba)

- **Labels:** logical pad 0–7 = printed labels 1 DRUM, 2 BASS, 3 CHORD, 4 LEAD, 5, 6 REC, 7 BPM, 8 OCT. Logical 8 is
  the center "A".
- **SPI1:** master, mode 3, 8 bit, MSB first, APB2 / 32 = 3.4 MHz (the stock speed index 3, table 0x0800DB24).
- **Frame:** when PB12 is high, pull PB2 low and clock 100 bytes, sending zeros (command 0). Then PB2 high.
  - Bytes 0–49: 25 big-endian 16-bit touch signals. Sensors 3g..3g+2 belong to group g, and group g to logical pad
    {5, 6, 7, 0, 1, 2, 3, 4}[g]. Sensor 24 is the center.
  - Stock use: value − 10, valid when 10 ≤ value < 1210, else 0.
  - Bytes 50–99: read as 0xFFFF on every sensor. The stock code stores them, but the chip sends nothing there.
- **Levels (M5, one touch per pad):** each pad has one strong sensor (135–289) and two weaker ones (15–186). The
  center reached 132. Our firmware takes the strongest sensor of a pad and the stock center hysteresis: touched
  above 75, released below 66. It worked on all 9 at the first try.
- **Rate (measured, PRD 0002 M6, `probe_pads`):**
  - Read on every PB12 high (our old way): 2,770 frames a second, 89 % of them repeats, only about 300 new frames a
    second. The constant reading seems to slow the chip down.
  - Read on the PB12 rising edge (stock, now `capsense_read`): 459 frames a second, 1 repeat in 2,293. Frames come
    0.47–3.9 ms apart, 2.2 ms on average.
  - PB12 dips low only briefly before a frame. Polled once per main-loop pass (up to 1.6 ms), 4.4 % of the edges
    were missed and frames came up to 15 ms apart. With an EXTI interrupt on the edge (as stock): 479 frames a
    second, no gap over 3.3 ms (PRD 0003, M5 runs 6 and 7).
  - Latency from the chip's report to sound: one frame (2.2 ms on average, 3.9 ms at most) plus one or two audio
    blocks (1.33 ms each). The chip's own scan delay is unknown.
- **Sensor layout (measured, M6):** in group g, sensor 3g is the inner part of the pad (it also picks up a touch on
  the center, up to 124). Sensor 3g+2 is the outer part toward the previous pad (pad 1: toward pad 8), sensor 3g+1
  the outer part toward the next pad. A slow slide from pad 1 to pad 8 went 11, 10, 14, 13, 15, 18, 19, 23, 22, 2,
  1, 5, 4, 8, 7: the rule fits pads 1, 2, 5, 6, 7 and 8; on pads 3 and 4 the inner sensor led (likely the finger
  path). On pad 1, the left edge gave 316 on sensor 11 and 24 on sensor 10; the right edge the opposite.
- **Touch signals on pad 1 (measured, M6), the strongest of the 3 sensors:**

  | Touch | Peak | Contact |
  | --- | --- | --- |
  | soft tap | 92–248 | 31–83 ms |
  | hard tap | 336–360 | 200–335 ms |
  | finger resting lightly | 304 | held |
  | pressing firmly | 328–344 | held |
  | center tap (sensor 24) | 208–224 | |

  - The signal reaches 90 % of its peak within the first one or two frames (10–20 ms), so a strength from the first
    frame adds no latency. Soft and hard taps differ clearly; resting and pressing differ only by about 10 %.
  - Untouched sensors stay at 16 or below; the neighbour pads at 32 or below while pad 1 is played. The touch
    threshold of 75 has margin.
  - Values above 289 occur (up to 360), so the old note "135–289" was one touch per pad, not the range.
- **Measured in play mode (PRD 0003, M2, `play`, 357 touches):**
  - After the start, the first frame showed 250 on the inner sensor of pad 6, then no frame for 50 ms: a false touch
    at every start. `capsense_init` now drops the frames of the first 500 ms.
  - The first frame of a touch is a median 65 % of the touch peak (28 % at worst); the larger of the first two frames
    a median 93 %.
  - A touch on "A" reaches the inner sensors of the pads (up to 0.6 of the center signal), never the outer ones (16
    at most).
  - A finger on the seam between two pads reaches the facing outer sensors of both (76–79 on the weaker side).
  - Middle of a pad: inner sensor high (65–197). Edge: one outer sensor about 100, the other about 5.
  - From the centre to the rim (measured, experiment PRD 0010 test 1c): the share of the two outer
    sensors in the sum of the three (the inner one minus the centre signal) was 0.16–0.40 near the centre, 0.57–0.75
    in the middle of a pad, 0.95–0.97 at the rim. The inner sensor lies toward the centre, the outer ones at the rim.

### IMU (stock init, `FUN_20010124`)

SPI3 mode 3, CS PA4. Read: register | 0x80.

| Step | Register | Value |
| --- | --- | --- |
| reset | 0x12 CTRL3_C | 0x81 (BOOT, SW_RESET), then 10 ms |
| check | 0x0F WHO_AM_I | 0x69 (LSM6DS3) or 0x6A (LSM6DSL); the code tries 10 times |
| accelerometer | 0x10 CTRL1_XL | 0x6F (416 Hz, ±8 g), read back to check |
| gyroscope | 0x11 CTRL2_G | 0x64 (416 Hz, 500 dps), read back to check |
| auto-increment | 0x12 CTRL3_C | read, then set bit 2 (IF_INC) |
| data | 0x22 onward | 12 bytes: gyro X, Y, Z, then accelerometer X, Y, Z |

Our `imu.c` copies this setup (SPI3 at 6.75 MHz instead of the stock speed) and adds the chip's tap detector, which
the stock code does not use: TAP_CFG 0x58 = 0x8E (X, Y, Z), TAP_THS_6D 0x59 = 8 (2 g at ±8 g), INT_DUR2 0x5A = 0x06.
TAP_SRC 0x1C bit 5 is a single tap.

**Measured (`probe_motion`, PRD 0002 M7):**

- WHO_AM_I 0x6A: Frederik's Orba has an **LSM6DSL**. 420 samples a second (416 Hz set).
- Lying still, pads up: X 8 mg, Y −22 mg, Z 1,037 mg (gravity on +Z); noise 2 mg.
- Largest change from rest, and the events above 0.4 g (merged when less than 80 ms apart):

  | Source | Events | Peak | Time above 0.4 g | Chip taps (2 g) |
  | --- | --- | --- | --- | --- |
  | knock on the body, about once a second | 16 | 2.1–5.6 g (15 of 16 at 2.7 g or more) | 38–52 ms | 7 |
  | pad strikes, soft and hard | 25 | 0.45–2.1 g | 0–24 ms (one 86 ms at 0.85 g) | 0 |
  | motor at 100 % | 0 | 0.16 g | | 0 |

  - A software threshold of 2.5 g on the change from rest finds 15 of 16 knocks and no pad strike. Adding "above
    0.4 g for 30 ms or more" finds all 16, but waits 30 ms.
  - The chip's tap detector with this setting finds fewer than half of the knocks: not usable as it is.
  - The motor shakes the body by 0.16 g only, far below a knock: a bump threshold works while the motor runs.
- Tilt while Frederik played: pitch −55° to +48°, roll −86° to +69° (from gravity; valid only while the Orba moves
  slowly).

**Measured in play mode (PRD 0003 M4, `play`, change from a 0.5 s rest filter):**

- Pad strikes shake the body by 0.8–1.9 g, always 0–7 ms after the CapSense sees the touch start.
- Knocks with the flat hand: 1.5–3.9 g, no touch. Handling (holding, moving): 1.4 g at most.
- A motor pulse of 30 ms at 65 % on each note: no shake above 0.8 g.

### Power behavior (measured)

- With USB plugged in, "off" on the stock firmware does not cut the power: the chip keeps running and USB stays
  enumerated. A power cycle needs USB unplugged first. (Our PB15 low does turn it off on USB: see Power and
  charger, measured.)
- With USB plugged in and the Orba fully off, the Mac sees nothing. A short press on power boots the code in flash.
- The ROM bootloader keeps the Orba on while USB is plugged in. It stayed in DFU for hours.

### USB device (ours, PRD 0025, measured)

- OTG FS on PA11 (D−) and PA12 (D+), AF10, slave mode, no DMA. VBUS sensing stays off and B-session valid is set by
  override. `usb_poll` follows the charger's external-power line PC2 (`power_usb`). Each time USB power comes (50 ms
  stable), the core gets a fresh RCC reset; when it goes, the core leaves the bus.
- **PA9 locks the port** (tests 2, 2b, 3, 3b–3d): after an unplug, the D+ pull-up holds the USB power line at about
  2.7 V, PA9 reads high, so code that follows PA9 never leaves the bus. The next USB-C port (the Mac, a USB-C
  charger) sees a voltage on the line and gives no power: its CC line flips between 1.68 V and 0 V (searching),
  pad lights show "USB power, no host". A USB-A port has no such check and works; turning the Orba off clears it.
  Fixed by following PC2 and a pull-down on PA9 (test 3e: each unplug turns the lights off at once, the Mac and
  the phone find the Orba every time).
- USB audio class 1: 48 kHz, 16 bit, stereo, asynchronous. EP1 OUT isochronous (196 bytes), EP1 IN the feedback
  (3 bytes, 10.14), FIFOs RX 128 words, TX0 32, TX1 16. Test VID/PID 1209:0001 (pid.codes) until the public release.
- Hosts seen: a Mac (macOS) and Frederik's phone. Both stall on the device qualifier (we are full speed only) and go
  on. The phone sends SET_RES for the volume, which we stall; it tries 10 times, then goes on. The phone reads the
  feedback each 1 ms, the Mac each 8 ms (`bRefresh` 3), so on the Mac 7 of 8 armed feedback packets are taken back
  (IISOIXFR). The Mac opens the stream when it plays sound and closes it a few seconds after.
- The USB interrupt takes at most 10,343 cycles (48 µs) and runs below the audio interrupt.
- Entering ROM DFU while the phone is the host: the phone cannot read DFU, and unplugging it leaves the Orba on
  battery in DFU, so it turns off. End test images on the Mac.

### DMA (stock)

| Peripheral | DMA | Use |
| --- | --- | --- |
| SAI2 B | DMA2 stream 6, channel 3 | audio out, circular, 16-bit, very high priority |
| I2C3 | DMA1 stream 4, channel 3 | LED writes |
| SPI1, SPI3 | DMA1 / DMA2 streams (not decoded) | CapSense, flash, IMU |

## STM32 memory, measured in DFU mode

`dfu-util -l` with the Orba in ST's ROM bootloader (USB 0483:df11, serial "STM32FxSTM32"):

| Alt | Region | Layout |
| --- | --- | --- |
| 0 | Internal flash, 0x08000000 | 4 × 16 KB, 1 × 64 KB, 3 × 128 KB = 512 KB (family map; the F730 is specified for the first 64 KB) |
| 1 | Option bytes, 0x1FFF0000 | 48 bytes |
| 2 | OTP, 0x1FF07800 | 528 bytes, all 0xFF (empty) |
| 3 | Device feature, 0xFFFF0000 | 4 bytes |

### Flash use

- Only 0x08000000–0x0800FFFF (the four 16 KB sectors) holds code. The rest reads as erased (0xFF), but it is
  outside the F730 specification.
- These 64 KB match the 0x08000000 part of `delorean_crc 0.15.13.hex` byte for byte.
- The vector table: stack top 0x20040000, reset handler 0x0800B8E1.
- The hex also holds 122 KB of code for 0x20010000 (SRAM1). This code lives in the W25Q40, not in internal flash
  (see External flash).

### Settings in sector 3 (measured, PRD 0002 M5)

`probe_settings` with `firmware/handpan/settings.c` ([ADR 0006](../handpan/adrs/0006-settings-in-flash-sector-3.md)):

- A save (one 64-byte slot, 16 words at x32) takes about 150 µs.
- The sector erase (16 KB) takes 218–219 ms. During it, flash reads stall, so the code and its interrupts stop.
- 301 saves in a row (one full sector and one erase): no error, and the newest record loaded after the erase.
- The record survived a real power cycle (USB out, power off, USB in, power on): the boot count went from 1 to 2.
- Flashing an image under 48 KB with dfu-util did not touch sector 3. The first save found a free slot among the
  stock data still in sector 3; restoring stock overwrites it again.

### Settings in sector 4 (measured, PRD 0025 M1)

`probe_settings` with `firmware/handpan/settings.c` in sector 4 ([ADR 0011](../handpan/adrs/0011-settings-in-flash-sector-4.md)),
two runs with a power cycle (USB out, power off for 1 minute) between them:

- The flash controller erases and programs sector 4 (SNB 4) without an error.
- Two pattern passes over all 16,384 words (an address hash, then its complement) and three erases: no bad word, in
  both runs.
- The erase of the 64 KB sector takes 460–468 ms (4 erases a run). During it, flash reads stall.
- A save takes 625 µs: the load scans 1,024 slots. 1,101 saves in a row (one full sector and one erase): no error,
  and the newest record loaded after the erase.
- The record survived the power cycle: the boot count went from 1 to 2.

### Sector 5 (measured, looper PRD 0001 M0)

`probe_store` (`firmware/looper`, image 62) with `firmware/looper/store.c` in sector 5, the saved loop of the looper:

- The flash controller erases and programs sector 5 (SNB 5) without an error.
- Two pattern passes over all 32,768 words and three erases: no bad word.
- The erase of the 128 KB sector takes 860–862 ms. During it, flash reads stall. It is 540 ms under the watchdog.
- 128 KB programmed word by word: 437 ms. A 16 KB record: 54 ms.
- The record survived a power cycle and a flash of `orba.bin`: read back over DFU
  (`dfu-util -a 0 -s 0x08020000:131072 -U build/device/sector5.bin`), every word right.

### Option bytes

Raw, from `build/device/option_bytes.bin`:

```text
0x00: ff aa 00 55 ff aa 00 55   USER 0xFF, RDP 0xAA
0x08: ff ff 00 00 ff ff 00 00   nWRP 0xFF: no sector write-protected
0x10: 40 00 bf ff 40 00 bf ff   BOOT_ADD0 0x0040
0x18: 00 20 ff df 00 20 ff df   BOOT_ADD1 0x2000
0x20: 00 ff ff 00 00 ff ff 00
0x28: ff 7f 00 80 ff 7f 00 80
```

- **RDP 0xAA is level 0:** no read protection. DFU can read and write all of the flash.
- **No write protection** on any sector.
- **Boot addresses:** BOOT_ADD0 0x0040 is the ROM bootloader (0x00100000), BOOT_ADD1 0x2000 is flash
  (0x08000000). This is the stock "normal" setting (`FUN_08007f20` writes exactly these values).

### How DFU mode works (measured)

- **BOOT0 is high in normal use**, so the chip boots through BOOT_ADD1, from flash.
- **Vol+ held at power-on pulls BOOT0 low.** The chip then boots through BOOT_ADD0, into the ROM. This is
  hardware: it worked with our own image in flash. Hold Vol+ first, press power, keep Vol+ held for about 2 s.
- **The stock serial command `?`** takes a software path: `FUN_08007ec8` sets BOOT_ADD1 to the ROM and resets.
  `FUN_08007f20` sets it back to flash. We do not use this path, because it writes the option bytes.
- **A reset boots flash again**, not DFU. To get back to DFU from running code, our image jumps into the ROM
  (`enter_dfu` in `firmware/shared/board.c`): SYSCLK back to HSI, PLLs and HSE off, USB OTG FS reset, NVIC cleared, VTOR = 0x1FF00000,
  interrupts unmasked, MSP and PC from 0x1FF00000. Without the USB reset and `cpsie i` the ROM does not enumerate.
- **The power button turns the Orba off** even while our image holds PB15 high, but not at once: `orba` has time to
  fade, save and turn off itself (PRD 0004 test 1).

### Development loop

1. Vol+ at power-on: DFU.
2. `dfu-util -a 0 -s 0x08000000:leave -D build/fw/m4.bin`: erases only the sectors the image covers, writes,
   and starts it.
3. The image ends with `enter_dfu`. The status block at 0x2003FF00 survives the jump:
   `python3 tools/read_status.py` (it runs `dfu-util -a 0 -s 0x2003FF00:256:force -U build/device/status.bin`).
   A probe image also leaves a test log at 0x20020000; the script saves it as `build/device/log_<image>.csv`.
   - **End a run on the Mac, never on the phone.** The phone cannot read DFU, and when you pull its cable, the Orba
     is in DFU on battery and turns off: the status is lost.
   - **If the Mac's USB-C port does not find the Orba**, connect a USB-A to USB-C cable to a USB-A port (the
     USB-C Digital AV Multiport Adapter has one). A USB-A port gives power without the USB-C check that refuses a
     USB power line that is not near 0 V (PRD 0025, "USB device"). It saved the logs of tests 3b to 3d.
   - **If a run cannot end** (its end condition never comes true), try other power sources: in PRD 0025 test 3c a
     USB-C power bank met the end condition (a CC line above 1.33 V) when the USB-A port did not. Otherwise only an empty
     battery or the unplugged battery stops it: the power button does not cut the power while our image runs. So
     gate the end of a test image only on a signal you have measured.
4. Back to our daily firmware (the normal end, since PRD 0004): `dfu-util -a 0 -s 0x08000000:leave -D
   build/fw/orba.bin`. It covers sectors 0–3 at most, so the settings in sector 4 stay.
   - **The second firmware, the looper** (`firmware/looper`, [spec/looper](../looper/docs/architecture.md)): `make -C firmware/looper`, then flash
     `build/fw2/loop.bin` (test, image 60) or `build/fw2/looper.bin` (daily, 61) the same way. It keeps its loop
     and settings in sector 5 and never writes sector 4, so both firmwares keep their own settings. One firmware is
     on the Orba at a time; flash `build/fw/orba.bin` to go back.
5. Back to stock (when Frederik asks, or when `orba` does not start): `dfu-util -a 0 -s 0x08000000 -D
   build/device/stock_flash64.bin`, read back and compare, then start it with the leave probe. It overwrites
   sector 3 (the stock settings); our settings in sector 4 stay. Checked: stock answered "Detected HW Version: 1".

## Backups

`build/device/` (git-ignored) holds the read-only backups of PRD 0001:

| File | SHA-256 |
| --- | --- |
| `flash.bin` (512 KB) | `e5a4aab6d03b43a3fbedfe687e73beff7345d4578f9d82589203182c641408e0` |
| `option_bytes.bin` | `35aec2597952285227250dd638bf536830fb84c42723cddce1d3d8490b70aca6` |
| `otp.bin` | `02e2663f4fb8f1edd44d9a3aa7d4921579f5bc5a31e5430ddfabc1e20f79c596` |
| `stock_flash64.bin` (the first 64 KB of `flash.bin`) | `cef76b5c0e102f50b25d5efff54839a51f86b1d0b852551fc4e5b79f744bc517` |

Copy them somewhere outside the repo too: `build/` can be deleted.

The flash backup does not hold the 122 KB of RAM code. That code is in the W25Q40. Only the app's update flow
(the hex, through DFU) restores it, so `build/stock/` stays the full restore path.

## Commands

```bash
dfu-util -l                                                        # list the DFU regions (Orba in DFU mode)
dfu-util -a 0 -s 0x08000000:524288 -U build/device/flash.bin       # read the flash (read-only)
dfu-util -a 1 -s 0x1FFF0000:48 -U build/device/option_bytes.bin    # read the option bytes (read-only)
dfu-util -a 0 -s 0x08000000:4:leave -U /tmp/probe.bin              # read 4 bytes, then start the code in flash
```

The last command writes nothing. dfu-util sends the leave request after the read, and the ROM jumps to 0x08000000
(checked: the stock firmware started, the serial port answered). The option bytes stay as they are.

The stock serial port (`/dev/cu.usbmodem*`) takes one-letter commands (switch in `FUN_08008a84`):

| Command | Does | Use it? |
| --- | --- | --- |
| `e` | prints "Detected HW Version: %u" | yes, read-only |
| `?` | sets BOOT_ADD1 to the ROM and resets: DFU | no, writes option bytes |
| `w` | forces the RAM code into the W25Q40 | never |
| `d`, `z`, others | set internal flags; not decoded | no |

Never write alt 1 (option bytes).

Flashing our image erases sector 0 (16 KB), so the stock firmware cannot boot until `stock_flash64.bin` is back.

## Reverse-engineering tools

How we found all this, the tools and a map of the stock functions: [reverse-engineering.md](reverse-engineering.md).
