# Firmware architecture

How our STM32 firmware is built, how to add to it, and what we still need to know for a firmware that Frederik can
use every day. The hardware facts are in [hardware.md](../../hardware/hardware.md). For a short start, see the
[development guide](../../../docs/development.md). The decisions are in ADRs
[0001](../adrs/0001-own-firmware-on-the-stm32-only.md)–[0008](../adrs/0008-crash-recovery-with-watchdog-and-reset.md).

## Build and run

```bash
make -C firmware/handpan                                        # build/fw/*.bin (arm-none-eabi-gcc, Homebrew)
dfu-util -a 0 -s 0x08000000:leave -D build/fw/m5.bin    # Orba in DFU (Vol+ at power-on): flash and start
python3 tools/read_status.py                            # after the image jumped back into DFU; also the test log
```

The full loop, with the way back to stock: [hardware.md, Development loop](../../hardware/hardware.md#development-loop).

- Compiler flags: Cortex-M7, Thumb, hard float (`fpv5-sp-d16`), `-O2 -ffp-contract=fast`, C11, `-Wall -Wextra
  -Werror -Wdouble-promotion`, freestanding, `-nostdlib` plus `-lgcc`. `-O2` (since PRD 0003 M9, was `-Os`): with
  `-Os` GCC called `pulse_tick` and `m_noise_from` once per sample, so the voice state stayed on the stack; with
  `-O2` the inner loops keep it in registers. `-ffp-contract=fast` lets `a * b + c` be one fused multiply-add
  (`-std=c11` turns that off). The play image grew from 26.8 to 35.0 KB of the 48 KB.
- [ADR 0009](../adrs/0009-main-loop-code-for-size.md) (PRD 0018): the image and the main-loop files (`COLD` in the
  Makefile) are built with `-Os`, linked first into one object (`gcc -r`); the audio files (`HOT`) with `-O2`. In an
  audio file, a function that does not run per sample or per strike (start-up, a new sound, the main loop) carries
  `NOT_PER_SAMPLE` (`modal.h`: `optimize("Os")`, empty on the host). A new file goes into `COLD` or `HOT`. Flash is
  the tight limit: check `arm-none-eabi-size` after each change.
- [ADR 0010](../adrs/0010-link-time-optimization-for-the-main-loop.md) (PRD 0023, accepted): the `COLD` partial link
  uses `-flto`, so GCC optimizes the main-loop files together (about 580 bytes in `orba`). `memset`, `memcmp` and
  `memcpy` in `board.c` are `used`: LTO emits calls to them after it has dropped unused code.
- One image is one `<name>.c` with `main()`, linked with the shared modules (`COMMON` in the Makefile). To add one,
  add its name to `IMAGES`.
- `play` (image 30) is the handpan of PRD 0003, the test build: it ends after 10 minutes or with Vol+ and Vol− held
  2 s, into DFU. `orba` (40) is the same `play.c` built with `DAILY` (PRD 0004): the firmware for daily use, with no
  end, the watchdog and the crash restart. `orba_fault` (41) and `orba_hang` (42) add `CRASH_TEST`: they crash 20 s
  after each start. `m4`, `m5` and `probe_*` are the test images of PRD 0001 and 0002.
- `firmware/looper` is a second firmware, the looper. Its build, modules and specs: [spec/looper/docs/architecture.md](../../looper/docs/architecture.md).

## Memory

| Region | Address | Use |
| --- | --- | --- |
| Flash sectors 0–3 | 0x08000000, 64 KB | vector table, code, constants, `.data` init values. The linker refuses a bigger image. Before PRD 0025 the images ended at 48 KB and sector 3 held the settings ([ADR 0011](../adrs/0011-settings-in-flash-sector-4.md)) |
| Flash sector 4 | 0x08010000, 64 KB | settings (`settings.c`, 1,024 slots). Outside the F730 specification, but tested (PRD 0025 M1). Flashing an image or restoring stock leaves it as it is |
| Flash sector 5 | 0x08020000, 128 KB | the looper's saved patterns and settings (`firmware/looper/store.c`, 2 slots of 64 KB; 8 slots of 16 KB before looper PRD 0003). Outside the F730 specification, but tested (looper PRD 0001 M0). `firmware/handpan` never touches it |
| DTCM | 0x20000000, 64 KB | `.data`, `.bss`, then the stack, which grows down from 0x20010000. No wait states. `play`: 18.2 KB used, 46 KB left for the stack (PRD 0018: the echo's 36 KB went) |
| SRAM1 | 0x20010000, 64 KB | `.sram`: DMA buffers (the audio buffer) and the reverb delay lines of the room sound (55 KB of float, `room.c`) |
| Test log | 0x20020000 – 0x2003FEFF | `LOG` in `board.h`: records of a probe image; survives the jump into the ROM |
| Status block | 0x2003FF00, 256 bytes | `struct status` in `board.h`; survives the jump into the ROM and a reset (not a power cycle) |

- No heap. The D-cache stays off, so DMA buffers need no cache maintenance; data in DTCM is fast without it. The
  I-cache and the flash ART are on.
- A DMA buffer, or a large buffer that does not fit in DTCM, goes into `.sram`:
  `__attribute__((section(".sram")))`. It is not zeroed at start: its init clears it.
- `m5.bin` uses 6.7 KB of flash and about 2 KB of RAM (largest: the drum voices 1 KB, the audio buffer 512 bytes).

## Time and interrupts

| Source | Rate | Does |
| --- | --- | --- |
| SysTick | 1 kHz | `millis()`, and copies it to `STATUS->ms` |
| DMA2 stream 6 | 750 Hz (64 frames at 48 kHz) | fills the free half of the audio buffer: drums and bass, ambience, handpan, the room sound on the handpan, limiter |
| EXTI 15..10 (IRQ 40) | about 450 Hz | counts the PB12 rising edges of the CapSense chip; `capsense_read` reads when the count changed |
| Every other vector | | `irq_default`: stores the fault PC, then returns into `enter_dfu(END_FAULT)`. With `DAILY`: mutes and resets ([ADR 0008](../adrs/0008-crash-recovery-with-watchdog-and-reset.md)) |
| IWDG | 2 s (1.4 s at the least) | `DAILY` only: started after the init, fed every main-loop pass; resets a hang |

- All interrupts have the default priority. Nothing else runs in an interrupt.
- The main loop polls everything else: the CapSense edge count, the buttons, the LED writes (blocking I2C,
  about 0.3 ms for each changed LED channel), and the volume every 100 ms.
- The longest audio interrupt: 57,322 cycles = 0.27 ms of the 1.33 ms block (20 %), rock groove, voices in DTCM,
  silent voices skipped (measured). With the voices in SRAM1 it was 132,000 cycles (46 %).
- Budget: the slowest block at most 40 % (115,200 cycles), proposed in
  [ADR 0007](../adrs/0007-audio-load-budget-40-percent.md); the 25 % of PRD 0002 L5 stays the aim for normal
  playing. Test 19 (PRD 0003): 32.8 % with the band, an ambience, chords and knocks, built with `-Os`.
- Handpan in play mode (PRD 0003, `play`): 46,573 cycles (16.2 %) at most. A voice copies its state into locals for
  the block: through pointers, every store to the output reloaded the state, and it was 71,595 cycles (24.9 %).

## Start and end of every image

```c
board_init(IMAGE_ID);   /* FPU, clock 216 MHz, SysTick, stock pin levels (charger off), TIM3, HW strap */
leds_init();
capsense_init();        /* only when the image reads the pads */
drums_init(AUDIO_RATE);
audio_init();           /* amplifier on and muted, the SAI plays silence */
delay_ms(50);
audio_volume(v);
audio_mute(0);
/* ... main loop ... */
audio_mute(1);
leds_shutdown();
enter_dfu(END_TIMEOUT); /* or END_BUTTON */
```

`enter_dfu` turns off the amplifier, the SAI and the DMA, switches the clock back to HSI, turns off the PLLs, resets
USB and the NVIC, then jumps into the ROM. A plain reset would boot our image again.

The daily image (`orba`, PRD 0004) never ends: it starts the watchdog after its init, and every turn-off (the power
button, the auto-off, an empty battery) fades the sound and the LEDs, saves the settings and calls `power_off`.
`board_init` drives PB15 high first and counts crash restarts from RCC_CSR (`restarts`, `crash`, `fault_pc` in the
status block).

## Modules

`audio`, `board`, `bump`, `capsense`, `daily`, `dial`, `imu`, `leds`, `modal`, `power`, `touch` and `link.ld` are in
`firmware/shared/`, with the looper. The others are in `firmware/handpan/`.

| Module | API | Notes |
| --- | --- | --- |
| `board` | `board_init`, `millis`, `delay_ms`, `buttons`, `motor(percent)`, `pin_out`, `pin_in`, `pin_af`, `enter_dfu`, `watchdog_start`, `watchdog_feed`, `STATUS`, `log_init`, `log_add` | startup, vector table, clock, stock pin levels, TIM3 (motor CH1, volume CH3), the test log, `memset`/`memcpy` |
| `leds` | `leds_init`, `led_rgb(pad, r, g, b)`, `leds_off`, `leds_gain(0..1)`, `leds_flush`, `leds_shutdown` | pad n lights LED 7 − n; `leds_flush` sends only changed channels |
| `audio` | `audio_init`, `audio_mute`, `audio_volume(0..100)`, `audio_headphones` | SAI2 B + DMA; volume through the stock speaker or headphone table; the block fill: `audio_mix`, the peak limiter, the music, the load per part |
| `mix` | `audio_mix`, `AUDIO_PARTS` (5) | the handpan's mix: drums and bass, the ambience, the handpan, hand drum and rain stick, the room sound; the music of USB audio in (PRD 0025) |
| `modal` | `m_exp`, `m_sin`, `m_cos`, `m_decay`, `m_sqrt`, `m_atan2_deg`, `m_noise`, `mode_set`, `mode_decay`, `mode_tick`, `pulse_set`, `pulse_start`, `pulse_tick` | the parts of the modal synths: resonators, the half-sine mallet pulse, noise, float math without libm (also the angles of `imu`, `dial`, `rainstick`). Portable C |
| `drums` | `drums_init`, `drums_play(pattern, bpm)`, `drums_pattern`, `drums_tempo`, `drums_stop`, `drums_render` (adds the drums and the bass), `drums_steps`, `drums_position`, `drums_follow`, `drums_level_db`; PRD 0018: `drums_hand_drum(drum)`, `drums_hand(stroke, muted, strength)`, `drums_hand_choke(stroke)`, `drums_hand_render` (adds the hand drum, into the room) | the band clock (a 16-step sequencer in the audio interrupt) and the hand percussion of PRD 0003: the click (pattern 0), patterns 1..8, `DRUMS_SILENT`. PRD 0005: an 8-bar phrase A B A B A B A F (B bars, ghost notes in patterns 4..8, a fill on beat 4 of bar 8), each hit within ±1.5 dB and 0-4 ms late (a delayed strike lands inside the block); the click stays exact. Each voice renders per resonator over the block and has its own noise (also for the variations), so the block size does not change the sound. `BAND_TRACE` (empty in the firmware) reports each strike to the host check. Portable C, checked by `tools/render_drums.c`. PRD 0018: the hand drum (djembe, conga, cajón: bass, tone, slap; muted at the strike) in 3 more voices of the same engine, checked by `tools/render_handdrum.c` |
| `handdrum` | `handdrum_reset`, `handdrum_frame(ev, n, centre, area, now, out)`, `handdrum_tick(now, out)`, `hd_pads` | PRD 0018: the hand drum strokes from the touches: the bass when the hand is over the centre, the slap at the very rim with at most 2 fingers, else the tone; one landing per hand (30 ms, a late pad can turn it into a bass with a choke); muted by a hand on a pad. Main loop. Portable C, checked by `tools/test_handdrum.c` with recorded touches |
| `bass` | `bass_init`, `bass_key`, `bass_pattern`, `bass_follow`, `bass_root`, `bass_step`, `bass_stop`, `bass_render` | PRD 0003 M7: a low handpan (the voice of `handpan.c`, `handpan_voice_*`, an octave below the Ding, ringing out, one voice per pitch), 8 two-bar patterns, the follow rule (beat 1 or 3 within a sixteenth, from the next note); the drum clock calls `bass_step` (the step in the 8-bar phrase, the fill flag) and `bass_render`. PRD 0005: each note 0-4 ms late, one note becomes the octave in bars 3-4 and 7-8, a rest under the drum fill. Portable C, checked by `tools/render_drums.c` |
| `handpan` | `handpan_init`, `handpan_tune(scale, root)`, `handpan_pad_of_note` (the zig-zag), `handpan_midi` (note 0, the Ding, is the key of the band and the drones), `handpan_steps(scale)`, `handpan_sound(sound)`, `handpan_strike(note, strength, position)`, `handpan_damp`, `handpan_choke`, `handpan_bump`, `handpan_tak`, `handpan_render` (adds to the buffer) | PRD 0003: 9 notes of 3 partials and the bump; PRD 0010: the tak, a second shell; PRD 0007: 8 sounds, each a table for the same voice (the bass uses it too); PRD 0018: 5 of them stay, `handpan_bump(strength, ring)` (a hand drum's side knock does not ring the Ding). PRD 0016: a struck note drives the matching partials of the other notes (resonance, in the audio interrupt); each strike varies a little and glides from a little sharp (the bass too). The main loop sets flags, the audio interrupt applies them at its next block. PRD 0028: the 8 scales from bright to dark, Mixolydian first; `handpan_init` tunes Kurd. Portable C |
| `touch` | `touch_frame(s, center, now, ev)`, `touch_pads` | PRD 0003: touch, strength (larger of the first two frames), position, damping hold, the seam rule. Portable C, checked by `tools/test_touch.c` |
| `dial` | `dial_frame(s)`, `dial_steps(step_deg)`, `dial` | PRD 0003 M6: the finger angle on the ring from the 16 outer sensors (the inner ones see "A"), the turn since the second frame of a touch, 15 degrees = moved, detent steps with one step of hysteresis. Portable C, checked by `tools/test_dial.c` with the slide recorded in PRD 0002 (`tools/slide_data.h`) |
| `ambience` | `ambience_init`, `ambience_play(k)`, `ambience_stop`, `ambience_root(ding)`, `ambience_follow(strength)`, `ambience_render` (adds) | PRD 0003 M8, PRD 0008: 4 drones on the root and its fifth (oscillators with PolyBLEP, filters; the level and brightness follow how loud you play; a new root after 0.5 s of rest, a 1 s crossfade) and 4 synthesized natural sounds (noise through slowly moving filters, random drops, crackles, chirps). Two slots for a crossfade, each with its own random state: it never repeats. The slow parts run every 32 samples, counted from the start, so the block size does not change the sound. Portable C, checked by `tools/render_ambience.c` |
| `room` | `room_init`, `room_set(on, mix)`, `room_render(in, out, n)` (adds the dry input and its room) | PRD 0003 M9: a mono reverb (Freeverb style, 8 damped combs and 4 allpasses, in SRAM1), on the handpan and (PRD 0018) the hand drum. The echo went with PRD 0018 (flash). The mix sets the reverb decay (about 1 to 5 s) and level (up to 1.3 times more at full mix, as loud as reverb and echo were). Off: the send closes, the tails ring out, and after 20 s the room stops computing. Portable C, checked by `tools/render_room.c` |
| `rainstick` | `rainstick_init`, `rainstick_gravity(g)`, `rainstick_render` (adds), `rain` | PRD 0011: the angle from gravity (0° pads up, 180° upside down, a 100 ms low-pass), a grain model (above 110° the grains run to the pad face, below 70° back, not between; upside down, all grains fall in about 5 s; they lie on the face that is down at power-on) and a dry voice of grains: noise clicks with crackle levels into 4 tick (2.5–8 kHz) and 2 wood (400–1,000 Hz) resonators in the rotated form that ring about one cycle; each grain retunes one of each, so no pitch rings on. Always on, a fixed level, into the room with the handpan. Portable C, checked by `tools/render_rainstick.c` |
| `controls` | `controls_init`, `controls_touch(ev, n, now, out)`, `controls_buttons(down, now, out)`, `controls_save`, `controls_restore`, `ctl` | PRD 0003: play mode and setup mode on the pads of PRD 0009, the taps, tap tempo, the band (drums or bass on), the volume buttons (held: repeat), the clock (`ctl.bpm`, `ctl.beat_ms`). `struct controls_saved` (16 bytes, with a layout version) is what `play` keeps in flash; `controls_restore` clamps every value, caps the volume at 60 % and sets the drums, the bass and the ambience off (PRD 0009: the Orba starts quiet). Returns actions for the sound; the image keeps the lights. Portable C, checked by `tools/test_controls.c` |
| `daily` | `daily_init`, `daily_used`, `daily_tick(power, usb, now)`, `daily_battery(volts, usb)`, `daily_gauge(volts)`, `day` | PRD 0004: the power button (a press after its first release), the auto-off on battery (10 minutes, a 10 s fade in `day.fade`), the low-battery LED (`day.low`), the charge level as 1..8 LEDs. Portable C, checked by `tools/test_daily.c` |
| `bump` | `bump_sample(a, now, last_touch, &bump)` | PRD 0003: a knock on the body. Change from a 0.5 s rest filter above 1.5 g, strength from the larger of two samples, 80 ms gap, dropped 20 ms after a touch. PRD 0010: `bump.below` when |Z| at the peak is above 1.5 times |X| and |Y|. Portable C, checked by `tools/test_bump.c` |
| `capsense` | `capsense_init`, `capsense_read(&frame)`, `capsense_frame(&frame)`, `capsense_pad(sensor)` | 25 signals per frame. `capsense_read` reads on the PB12 rising edge or after 50 ms (stock). The touch logic (strongest sensor, 75/66) lives in the image |
| `power` | `power_init`, `power_battery`, `power_adc`, `power_usb`, `power_charging`, `power_charger_on`, `power_task(volts, hold)`, `power_off` | the stock charger rule and low-battery count ([hardware.md, Power and charger](../../hardware/hardware.md#power-and-charger-stock-01513-decoded)). `hold` counts as without USB: the charger off, the low-battery cut on (PRD 0025 F13: while the music stream is open) |
| `settings` | `settings_load(&data, size)`, `settings_save(&data, size)`, `settings_full` | up to 48 bytes in flash sector 4; `settings_full`: the next save erases the sector. `settings_erase`, `settings_program` for `probe_settings` only |
| `usb` | `usb_init`, `usb_poll`, `usb` (counters, `configured`, `alt` = 1 while the music stream is open) | PRD 0025: the OTG FS device on PA11 / PA12, bare metal, slave mode (`usb_poll` in the main loop: a fresh start of the core each time USB power comes, off the bus when it goes; it follows PC2 via `power_usb`, not PA9, see hardware.md "USB device"): control transfers on EP0, the music on EP1 OUT (isochronous, the frame parity set for each packet), the feedback on EP1 IN. Its interrupt runs below the audio interrupt. No VBUS sensing: B-session valid by override |
| `uac` | `uac_descriptor`, `uac_request`, `uac_open`, `uac_put`, `uac_feedback`, `uac_take`, `uac` | PRD 0025: USB audio class 1 as stock 0.15.13 (48 kHz, 16 bit, stereo, asynchronous), a master mute and volume (-60..0 dB) for the host, a ring of 512 frames held near 192 by the feedback (our true rate 47,991.07 Hz). `audio.c` adds the music after the limiter. Portable C, checked by `tools/test_usb.c` |
| `imu` | `imu_init`, `imu_accel`, `imu_tap`, `imu_angles` | LSM6DS3/DSL on SPI3 (6.75 MHz), stock setup plus the tap detector |

`buttons()` returns bit 0 = Vol+, bit 1 = Vol−, bit 2 = Power, 1 = pressed. Logical pads 0–7 are labels 1–8;
`CAP_CENTER` (8) is the center "A".

## Rules for firmware code

- Registers, no HAL, no CMSIS, no libc ([ADR 0002](../adrs/0002-bare-metal-without-hal.md)). Each module defines
  only the registers it uses, as `REG(address)`. Take the values from the stock disassembly and say where they come
  from (address or function) in a short comment.
- `float` only, literals with `f`. No libm: `modal.c` has `m_exp`, `m_sin`, `m_cos`, for setting coefficients, not per sample.
- Data shared with an interrupt is `volatile`.
- Every wait has a timeout in real time (`millis()`), never a loop count.
- Pins start at the stock `MX_GPIO_Init` levels (`board_init`). Never drive the SPI3 chip selects low unless an
  image talks to that chip. Never write the W25Q40 or the option bytes.
- Every test image ends with `enter_dfu`, so the status block can be read. The daily image never enters DFU; it
  turns off. Never start the IWDG in an image that enters DFU afterwards: the ROM would be reset. When `struct status` changes, change
  `FIELDS` in `tools/read_status.py` too. A probe image with a log adds its record to `LOGS` there.
- The charger stays off (PD2 high, `board_init`) unless the image runs `power_task` about once a second. Never drive
  PD2 low anywhere else.
- An image that runs on battery calls `power_task` and turns off (`power_off`) when it returns 1. A test on battery
  turns off by itself within 10 minutes.
- Settings: a save takes about 625 µs (measured: mostly reads of the 1,024 slots; the writes stall flash for about
  20 µs), fine while playing. An erase, once every 1,024 saves, stalls code and interrupts for 460–468 ms (measured,
  ADR 0011), and the audio repeats its last buffer. So `play` skips
  a save that must erase while it plays (`settings_full`) and makes it at the end of the run, muted. A power loss during
  that erase loses the settings (defaults at the next start); a second sector (5) would fix it. The slot format has a version (`FORMAT`); a new layout gets a new value and keeps reading the old one.
- Sound changes: run the host checks (`tools/render_drums.c`, `tools/render_handpan.c`, commands in CLAUDE.md) and
  listen to the WAVs before they go onto the Orba.

## Gaps before a firmware for daily use

Our test images run for a minute, on USB, and then go back to DFU. A firmware Frederik uses every day still needs
the following. [PRD 0002](../prds/0002-learn-the-rest-of-the-hardware.md) closes these gaps.

Status: M1–M7 are done and measured. Left for M8: Frederik checks the docs. Still open, not blocking:
the charger IC and a temperature input. (Charging while off on USB: it charges, seen by Frederik.)

| Gap | Why it matters | What we know | Check |
| --- | --- | --- | --- |
| **Charger and battery safety** | On battery, without the stock charger logic, the battery can overcharge, run too deep or overheat | Closed (M2, M4, measured): PD2 low starts the charge within 2 s, PD2 high stops it at once; PC2 and PA9 follow USB; the rule in `power.c` (stock: charge below 3.92 V, stop at 4.12 V, off below 3.695 V) switched as expected. Until PRD 0015 the battery read about 7 % low (3 cycles of sampling), so the rule never saw 4.12 V and the charger IC's own end of charge stopped it; since PRD 0015 (480 cycles) the reading matches stock. Charging while the Orba is off on USB works (Frederik). Open: the charger IC, a temperature input (stock 0.15.13 has none that works; PB0 and PB1 are not thermistors) | `probe_power` (M2, M4) |
| **Power on and off** | The firmware must turn the Orba off (and stay off) | Closed (M3, measured): PB15 low (`power_off`) turns the Orba off, also on USB, charging or not. The power button cuts power in hardware even while PB15 is high | `probe_power`, Vol− held (M3) |
| **Settings storage** | PRD 0003 (the handpan) wants the last scale, root, tempo, room sound and vibration after power-on | Closed (M5, measured): flash sector 3, 64-byte slots with sequence number and CRC (`settings.c`); a save takes 150 µs, an erase 219 ms; a record survives a power cycle. Since PRD 0025 (ADR 0011): sector 4, a save 625 µs, an erase 465 ms, images up to 64 KB | `probe_settings` (M5; PRD 0025 M1) |
| **Speaker** | Most use is without headphones | Closed (measured): the rock groove at volume 30 played from the speaker; PB4 reads low without headphones | `probe_pads` (PRD 0001, M4) |
| **Audio load** | PRD 0003 needs 9 notes, drums, bass, reverb and delay at once | Closed (M6, measured): 57,322 cycles = 20 % of the block with the rock groove (was 46 %): voices in DTCM, silent voices skip their resonators (same sound, checked on the host). RAM estimate: a Freeverb-style reverb (8 combs, 4 allpasses) needs about 13,700 samples (55 KB as float, 27 KB as 16 bit); a 1 s delay 94 KB at 16 bit. Free after PRD 0002: about 60 KB DTCM, 63 KB SRAM1, 127 KB from 0x20020000 (the test log region) | `probe_pads` (M6) |
| **CapSense rate** | Reading old frames wastes time; reading too slowly adds latency | Closed (M6, measured): `capsense_read` reads on the PB12 rising edge or after 50 ms, as stock: 459 new frames a second, 2.2 ms apart on average. The old way read 2,770 a second, 89 % repeats. Strength, position (3 sensors per pad) and the ring order are in hardware.md | `probe_pads` (M6) |
| **Haptic motor PWM** | PRD 0003 has 4 vibration levels: off, low, medium, high | Closed (M7, measured): `motor(percent)`, TIM3 CH1 PWM at 26 kHz. Felt from 20 % duty; 30 %, 65 % and 100 % feel clearly different (low, medium, high for PRD 0003); shortest felt pulse 30 ms at 100 %. Stock uses 49–98 % for 50 ms on a pad hit | `probe_motion` (M7) |
| **IMU** | PRD 0003 plays a sound on a knock (the bump); experiment PRD 0005 has ideas for tilt and roll | Closed (M7, measured): LSM6DSL. Knocks peak at 2.1–5.6 g, pad strikes at 2.1 g or less, the motor at 0.16 g: a software threshold of 2.5 g finds 15 of 16 knocks and no pad strike. The chip's tap detector finds fewer than half. Pitch and roll from gravity (`imu_angles`) | `probe_motion` (M7) |
