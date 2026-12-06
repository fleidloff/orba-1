# PRD 0025: USB audio in, to jam along with music

- Status: done, checked by Frederik on the Orba; F13 (no charging while music plays) to check in daily use
- Owner: Frederik
- From: the stock firmware 0.15.13 ("Artiphon Orba Speaker", [PRD 0001](0001-own-firmware-on-the-orba-1.md));
  related: [experiment PRD 0004](../experiment-prds/0004-usb-audio-to-a-speaker.md) (the other direction: the Orba
  as a USB host that plays into a speaker)
- Changes: the memory map ([architecture.md](../docs/architecture.md)),
  [ADR 0006](../adrs/0006-settings-in-flash-sector-3.md) (the settings move to sector 4)
- Touches (first guess): a new `firmware/handpan/usb.c` and `usb.h` (USB device, audio class), `firmware/shared/audio.c` (mix the
  music in), `firmware/handpan/play.c` (start USB, debug fields), `firmware/shared/link.ld`, `firmware/handpan/settings.c` and `settings.h`
  and `firmware/handpan/probe_settings.c` (the settings in sector 4, M1), a new ADR 0011, `firmware/handpan/Makefile`, a new `tools/test_usb.c`, `spec/hardware/hardware.md`, `spec/handpan/docs/architecture.md`,
  `docs/manual.md`, `docs/development.md`, `README.md`

## Problem

- The stock firmware was a USB speaker. A computer or a phone saw "Artiphon Orba Speaker" and played into it.
- Our firmware has no USB code. With our firmware, the computer sees nothing on the USB-C port. USB only gives power.
- Frederik wants to play music from the computer or phone through the Orba and play along on the pads.
- The daily image `orba` has 472 bytes of flash free (of 48 KB); `play` has 16 bytes free. A USB device with an audio
  stream needs more (estimate: 2.5 to 3.5 KB, not measured).

What the stock firmware did (its USB descriptors, read from `delorean_crc 0.15.13.hex` at `0x0800D248`):

| Part | Stock 0.15.13 |
| --- | --- |
| Class | USB Audio Class 1, full speed, with an interface association (beside CDC serial and MIDI) |
| Format | PCM, 2 channels, 16 bit, 48 kHz only |
| Stream | isochronous OUT endpoint 0x03, asynchronous, up to 196 bytes (49 frames) per 1 ms |
| Clock | a feedback endpoint 0x83 (3 bytes, every 8 ms): the host follows the Orba's 48 kHz clock |
| Controls | a feature unit with mute only, no volume |
| Output | terminal type 0x0301 (speaker) |

## Goal

1. Frederik connects the Orba to his phone (mostly) or his Mac with a USB-C cable. The Orba shows up as an audio output. He plays
   music into it and plays along on the pads.
2. The music and the Orba sound together, on the speaker and in headphones, without clicks or dropouts.
3. All the Orba does today stays as it is: sounds, controls, charging, the way back to stock.

## Users

| User | Wants |
| --- | --- |
| Frederik | music from the phone (mostly) or the Mac through the Orba, to jam along |
| A player of the public firmware | the same, without a driver |

## User stories

1. I connect the Orba to my phone. The phone plays into "Orba" (on the Mac: I choose "Orba" in the sound output
   list). I start a song. I hear the song on the Orba's speaker.
2. I play the handpan to the song. I hear both. The phone's volume buttons set the song. Vol+ and Vol− on the Orba
   set the level of both.
3. I plug in headphones. I hear the song in stereo and the Orba in the middle.
4. I play music from my phone. The Orba does not charge from the phone, so the phone's battery lasts longer.
5. I connect the Orba to a USB charger. It charges as today. Nothing else changes.
6. I hold Vol+ at power-on. The Orba goes into DFU as today.

## Scope

### In scope

- A USB audio device on the USB-C port, like the stock one: 48 kHz, 16 bit, stereo, asynchronous with feedback.
- The music in the output mix, in front of the volume control.
- Room in flash for the USB code (open question 1).

### Out of scope

- USB MIDI and the CDC serial port of the stock firmware.
- The Orba's sound to the computer (USB audio out, to record the Orba).
- Other sample rates than 48 kHz. The Mac and the phone convert to 48 kHz themselves.
- The Orba as a USB host ([experiment PRD 0004](../experiment-prds/0004-usb-audio-to-a-speaker.md)).
- Effects on the music (the room, a filter).

## How it works

### The USB device

- Our own bare-metal code for the OTG FS controller (PA11, PA12), no ST HAL
  ([ADR 0002](../adrs/0002-bare-metal-without-hal.md)). The stock descriptors are the model: audio only, no CDC and
  no MIDI.
- The 48 MHz USB clock already runs from PLLSAI P (hardware.md, Clocks).
- The host sends 48 samples (sometimes 47 or 49) each 1 ms. A small ring buffer (about 4 ms) sits between the USB
  interrupt and the audio interrupt.
- The feedback endpoint tells the host the true rate of our 48 kHz clock (SAI2 from PLLI2S). The host then sends
  exactly as many samples as we play. No resampler, little CPU.
- A host check (`tools/test_usb.c`) checks the descriptors, the ring buffer and the feedback value.

### The mix

- The host's volume (the phone's buttons, the Mac's keys) sets the music only: a feature unit with mute and volume,
  applied to the music before the mix.
- The music adds to the Orba's mix in front of the volume control, so Vol+ and Vol− set both.
- The music does not go into the room. The Orba's sounds stay bit for bit as today (the render checks).
- Headphones: the music in stereo, the Orba in the middle as today. Speaker: the music as (L + R) / 2.
- No music, or the stream stops: silence, no click (a short fade of the last block).

### Room in flash

The 48 KB of code are full. Frederik chose A:

- **A (chosen). The settings into sector 4, the code into sectors 0 to 3 (64 KB).** Sector 4 (64 KB at 0x08010000) is in the
  untested upper flash (hardware.md, "64 KB flash, not 512 KB"). The settings have a CRC, so a bad sector only loses
  the settings (defaults at the next start), never the code. Frees 16 KB of code for this and later PRDs. Needs a
  probe of sector 4 first (`probe_settings` on sector 4) and an ADR. Against: an erase of 64 KB stalls the code
  longer than the 219 ms of today (about 0.5 to 1 s, to measure), once every 1,000 saves.
- **B. Make 3 KB of room in the 48 KB.** Remove a feature, or more code for size. Against: no feature is free to go,
  and the `-Os` and LTO steps are done (ADR 0009, ADR 0010).
- **C. The USB code into sector 4.** Against: code in untested flash can crash the daily image.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | With a USB host (Mac, Windows, Linux, iPhone or Android with USB-C), the Orba shows up as a USB audio output named "Orba", without a driver: USB Audio Class 1, 48 kHz, 16 bit, 2 channels |
| F2 | The music plays mixed with all the Orba's sounds, on the speaker and in headphones. Vol+ and Vol− set the level of both |
| F3 | Headphones: the music in stereo. Speaker: (L + R) / 2 |
| F4 | 10 minutes of music: no click and no dropout. The stream is asynchronous with a feedback endpoint, as in stock 0.15.13 |
| F5 | The music does not go into the room. Without music, the output is bit for bit as today (the render checks pass unchanged) |
| F6 | The busy case with music stays under 40 % audio load ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)) |
| F7 | Charging, the gauge, the auto-off and the power button work as today. The charger stays under the stock rule ([ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md)) |
| F8 | On a charger without data, or without USB, the Orba starts and plays as today, with no wait |
| F9 | ROM DFU (Vol+ at power-on) works as today. The test images still end with `enter_dfu`, and `read_status.py` still reads the status block |
| F10 | The host's volume (the phone's buttons, the Mac's keys) sets the level of the music only, with mute. Vol+ and Vol− set the level of both. Checked on Frederik's phone and on the Mac |
| F11 | The settings live in sector 4 (0x08010000), the code in sectors 0 to 3 (64 KB). A bad record or a bad sector gives the defaults, never a crash. `orba` keeps at least 256 bytes free |
| F12 | `docs/manual.md` (a section "Play along with music", with the line "While music plays from USB, the Orba does not charge: the gauge does not pulse"), `docs/development.md` (the USB files), `README.md` (the feature list), `spec/hardware/hardware.md` (the USB device) and `spec/handpan/docs/architecture.md` (the module, and the memory map if it changes) are up to date |
| F13 | The charger stays off while the host has the music stream open (alternate setting 1), on every host. When the host closes the stream, the stock rule runs again as today. The low-battery cut still works |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | The settings into sector 4, the code into sectors 0 to 3, ADR 0011 (changes ADR 0006) | a probe of sector 4 on the Orba (writes, an erase, a power cycle; the erase time); `make -C firmware/handpan`, all host checks |
| M2 | `probe_usb`: the USB device alone, a test tone from the Mac | the Mac shows "Orba"; Frederik hears the song; the log shows underruns, overruns and the feedback value; does the Mac switch its output to the Orba by itself (F13 then pauses charging on Mac sounds)? |
| M3 | F1 to F12 in `orba` and `play`, `tools/test_usb.c` | `make -C firmware/handpan`, all host checks |
| M4 | Frederik jams for 10 minutes (`play`, with the busy case), then `orba` daily | by ear; status block: load, underruns |

## Where we are

On `feat/prd-0025-usb-audio-in`. M1 and M2 are committed (8c9e91d, 6154129); M3 is in the working
tree, not committed.

- **M1 done.** The settings live in flash sector 4, images may use 64 KB (ADR 0011, accepted). Test 1 passed twice.
  Docs updated (architecture.md, hardware.md, development.md, how-we-did-it.md, reverse-engineering.md, README.md).
- **M2 built, in test.** New: `firmware/handpan/usb.c` and `usb.h` (the OTG FS driver: EP0, isochronous EP1 OUT for the
  music, EP1 IN for the feedback, a fresh start on each cable change via PA9), `firmware/handpan/uac.c` and `uac.h` (the
  descriptors, volume and mute for the host, the ring buffer of 512 frames, the feedback from 786,286 = 47,991.07 Hz),
  `firmware/handpan/probe_usb.c` (image 28), `tools/test_usb.c` (passes). `audio.c` adds the music after the limiter,
  `board.c` has the USB interrupt (67), `tools/read_status.py` reads the log of image 28, `CLAUDE.md` has the check
  command, architecture.md has the `usb` and `uac` rows.
- **Test 2:** the Mac works (music, the Mac's volume and Vol+ / Vol−). The phone configured the Orba (pad 1 amber)
  but never opened the stream. A cable change then broke the connection. The status was lost.
- **Tests 2b and 2c:** the phone plays now (the fresh USB start fixed it), and so does the Mac. In 2b, the Mac did
  not set the Orba up once after the phone (pad 1 dim white); in 2c this did not come again. Not understood yet.
- **M3 built, all host checks pass.** `play.c` (so `orba` and `play`) starts the USB device
  (`usb_init`) and polls USB power each pass (`usb_poll`). `power_task(volts, hold)`: while the stream is open
  (`usb.alt`), the battery counts as without USB: the charger off, the low-battery cut on, and when the stream
  closes it charges at once as after a new plug-in (F13). The low-battery LED also shows then. `debug[44]` of
  `play`: music frames lost (low 16 bits), seconds with the stream open (high 16 bits). Docs: manual ("Play along
  with music"), README, development.md, hardware.md ("USB device"), architecture.md. Not done: a fade when the
  music stops without silence first (a cable pulled while it plays may click).
- **The Mac fault is fixed** (tests 3–3e): `usb_poll` follows PC2 (`power_usb`), not PA9, and PA9 has a pull-down.
  With no cable, our D+ pull-up held the USB power line up, PA9 stayed high, and a USB-C port then gave no power.
  PB1 is the USB-C CC line. Details in hardware.md, "USB device".
- **M4 (tests 3 and 4):** about 8 minutes of jamming on the phone in test 3 ("great"), the busy case with music at
  37.4 % in test 4, cable changes phone ↔ Mac work. Open: F13 with a battery under 3.92 V (to check in daily use:
  the gauge must not pulse while music plays). Then `orba` daily.
- **On the Orba now:** `probe_usb` or `orba` of this branch.
- **Flash:** `orba` 51,896 bytes of 65,536, `play` 52,404, `probe_usb` 36,144.
- **Open before the public release:** a real USB product ID (now the pid.codes test ID 1209:0001).

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `probe_settings` (image 22) | M1, ADR 0011 | Vol+ at power-on (DFU), `dfu-util -a 0 -s 0x08000000:leave -D build/fw/probe_settings.bin`. The pads glow dim blue for about 10 s, then green (all checks passed) or red, for 4 s; then DFU. Run `python3 tools/read_status.py`. Then the power cycle: USB out, power off, wait 1 minute, USB in, press power (no Vol+): the probe runs again and must show 2 green LEDs. Run `read_status.py` again. Then flash `build/fw/orba.bin` of this branch (settings in sector 4; your settings go back to the defaults once). If a check fails: do not flash `orba` of this branch, ask Claude for `orba` from `main` | run 1: `debug[7]` 1, `debug[8]` 0 (erase and program errors), `debug[9]` 0 (bad words), `debug[10]` the 64 KB erase in µs (must be well under 1.4 s), `debug[5]` the erase in a save, `debug[11]` a save without an erase. Run 2: `debug[0]` 1 (the record survived the power cycle), `debug[1]` 2, again all checks passed. **Result:** both runs green, all checks passed. Run 1: no erase or program error, no bad word, the 64 KB erase 465 ms (468 ms in a save), a save without an erase 625 µs (the scan of 1,024 slots; was 150 µs), the first save 282 µs. Run 2 after 1 minute off: `debug[0]` 1, `debug[1]` 2 (the record survived), erase 460 ms (463 ms), no bad word. M1 passed: sector 4 holds the settings, the erase stays far under the watchdog's 1.4 s |
| 2 | `probe_usb` (image 28) | M2 | Vol+ at power-on (DFU), `dfu-util -a 0 -s 0x08000000:leave -D build/fw/probe_usb.bin`. Unplug the Mac, connect the phone with a USB-C cable. Pad 1 amber = the phone sees the Orba. Play a song: pads 1–2 blue (stream open), then 1–3 green (music plays). Listen on the speaker for 2 minutes; try the phone's volume buttons and Vol+ / Vol− on the Orba; pause and play again; plug in headphones for 1 minute (stereo?). Then connect the Mac: does its sound switch to "Orba" by itself? Choose "Orba" in the Mac's sound output, play a song for 1 minute. End: Vol+ and Vol− held 2 s (or 10 minutes), then `read_status.py`, then flash `build/fw/orba.bin` | status: `debug[6]` underruns (one each pause is fine), `debug[7]` overruns 0, `debug[8]` lost music frames small, `debug[2]` stalls (`debug[3]` names the last one), `debug[16]` USB interrupt cycles; the log: the fill stays near 192 × 256, the feedback near 786,286. Frederik: does the phone see "Orba", clicks or dropouts, the level, the phone's volume buttons, stereo in headphones, the Mac. **Result:** status lost (the Orba was off before DFU). Frederik: the Mac found "Orba", the music played, the Mac's volume and Vol+ / Vol− both set it. The phone: only pad 1 (configured, the stream never opened), no sound. Back on the Mac: not found again; then the Orba was off, no light. Likely: the probe had no cable-change handling (no state reset when USB power goes), and its 10-minute end jumped into DFU on battery, which turns the Orba off |
| 2b | `probe_usb` (image 28, with a fresh USB start on each cable change, a log of each setup request, no end on battery) | M2 | As test 2, but first the phone, then the Mac, then the phone again. Watch pad 1: dim white = USB power but no host yet, amber = the host configured the Orba. End with the cable in (on battery the end waits, pad 8 blinks red): Vol+ and Vol− held 2 s, then `read_status.py`, then flash `build/fw/orba.bin` | the log's kind-1 rows: each request of the phone and its answer (where does the phone stop?); `debug[18]` USB starts, one per cable change; as test 2. **Result:** Mac at boot, then the phone: pads 1–3, the music played (a fix of test 2). Then the Mac: only pad 1 dim white (USB power, the Mac did not set the Orba up). Then the phone again: pads 1–2 blue (stream open), no sound. The status was lost: the run ended on the phone, and the change to the Mac for the read put the Orba in DFU on battery (a wrong step in the test; end always on the Mac) |
| 2c | `probe_usb` (image 28), as 2b | M2 | Power on at the Mac, then the phone (play 10 s), then the Mac (play). End on the Mac: Vol+ and Vol− held 2 s, then `read_status.py` | as 2b. **Result:** all worked: music on the phone and on the Mac. Phone: 48,000 frames/s, fill about 176 of 512 frames, the feedback 786,320–786,420, no lost packet while it played, one underrun when the cable went out. It asks for the feedback each 1 ms. It sends SET_RES for the volume, which we stall; it tries 10 times, then goes on (harmless). Mac: it asks for the feedback each 8 ms (as `bRefresh` 3 says), so 7 of 8 armed feedback packets are taken back (`debug[9]` about 875/s, harmless); it closes the stream when the sound stops. USB interrupt max 10,343 cycles (48 µs). The change Mac → phone was so fast that PA9 did not drop (`debug[18]` 2: the phone's USB reset was enough). The fault of 2b (the Mac does not set the Orba up after the phone) did not come again |
| 3 | `play` (image 30) | M4: F2–F4, F6, F10, F13 | Vol+ at power-on (DFU), `dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin`. Connect the phone, play music. Jam for 8 minutes: the busy case (drums 8, bass 8, a drone, the room at 100 %, many hard notes and chords) for 1 minute; the phone's volume and Vol+ / Vol−; headphones for 1 minute (the music in stereo?); pause and play on the phone. Change the cable phone → Mac → phone → Mac, and play a song on the Mac each time. If pad 1 stays dark on a host, note it. **End on the Mac before the 10 minutes** (the run ends by itself at 10 minutes, wherever the cable is): Vol+ and Vol− held 2 s, then `read_status.py`, then `dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin` | `isr_max_cycles` under 115,200; `audio_err` 0; `debug[44]` low 16 bits = frames lost (one each pause or cable change is fine), high 16 bits = seconds with the stream open; `debug[13]` seconds with the charger on (with a battery under 3.92 V it must not grow while music plays); `debug[3]` the longest main-loop pass (a cable change adds 50 ms). Frederik: clicks or dropouts, the balance of music and Orba, the volumes, stereo in headphones, each host found after a cable change | **Result:** the phone part: "great": the balance set with the phone's volume, stereo in headphones, no dropout by ear. The Mac after the phone did not find the Orba (its port saw the cable for 0.19 s, then nothing); the status was lost. The busy-case load with music is not measured yet |
| 3b | `probe_usb` | the Mac fault | Mac at boot, phone, pull the cable at the Orba, watch pad 1 with no cable, then the Mac; end on a USB-A cable (the adapter's USB-A port) | **Result:** pad 1 stayed white (PA9 high) for 10 minutes with no cable; the log: PA9 high for the whole run (`debug[18]` 1: no cable change seen) |
| 3c | `probe_usb` + a log of PB1, PA9, PC2, PC3, PD2, PB9 | the Mac fault | as 3b | **Result:** PB1 is the USB-C CC line, not VBUS (1.68 V Mac, 0.42 V phone, 0.45 V USB-A cable, 0 V none). After the phone: CC 0 V, PC2 high (no power) at once, but PA9 high. The Mac's port then searched for 23 s (CC flips 1.68 V / 0 V every 250 ms) without giving power. A first end condition on PB1 above 4 V hung the run (only a power bank ended it): ends now need a configured host |
| 3d | `probe_usb`, pull-down on PA9 | the Mac fault | as 3b, fast pulls | **Result:** the same: PA9 stays high against the pull-down, PC2 follows each unplug. Cause: with no cable, the D+ pull-up of our USB device holds the USB power line (likely through the port's protection diode), so code that follows PA9 never leaves the bus, and a USB-C port gives no power to a line that is not near 0 V |
| 3e | `probe_usb`, `usb_poll` follows PC2 (`power_usb`), PA9 pull-down kept | the Mac fault | as 3d, three rounds phone ↔ Mac | **Result:** fixed: each pull turns the lights off at once, the Orba turns amber on any host, music from the Mac and the phone |
| 4 | `play` (image 30, with the fix of 3e) | M4: F2–F4, F6, F10, F13 | as test 3 | as test 3. **Result:** 2 minutes (Frederik: no time for 10), with the busy case and cable changes phone ↔ Mac: `isr_max_cycles` 107,612 (37.4 %, under 40 %; 36.4 % without music), 2 music frames lost with the stream open 93 s, 5 USB starts, no error, no crash; touch to sound max 6.2 ms, average 4.0 ms. The charger was never on (battery 4.11 V, above 3.92 V), so F13 is not exercised yet. The longest main-loop pass is 50 ms: the 50 ms wait of the USB start at each plug-in |

## Risks

- **Flash.** The main risk. See open question 1.
- **The Mac switches its output.** macOS can switch to a new audio device when it is connected. Then each charge on
  the Mac would move the Mac's sound to the Orba. The stock firmware had the same behavior (not checked).
- **A phone as the host.** The phone powers the Orba. The Orba does not charge while music plays (F13), but it
  still runs from the phone's power (to measure: the current).
- **Charging current.** A configured device may take what its descriptor asks for (stock: to read). Today our image
  never enumerates and charges anyway. The charger rule does not change.
- **The audio interrupt.** The USB interrupt must never delay the audio interrupt. The audio interrupt keeps the
  higher priority.
- **License.** funky-monkey-1's USB code is GPL-3.0: read it for reference only. We write our own from RM0431 and
  the USB Audio Class 1 spec.

## Decision records

Taken with Frederik:

- **Room in flash: the settings move to sector 4.** The settings have a CRC, so untested flash can only lose the
  settings, never the code. It frees 16 KB of code. B (cut 3 KB) had no feature to cut; C (code in sector 4) could
  crash the daily image. After test 1 (M1 passed) Frederik accepted ADR 0011.
- **The host's volume sets the music, Vol+ and Vol− set both.** Frederik sets the balance on the phone while he
  plays. Stock had mute only. Mostly the phone is the host, not the Mac.
- **No charging while music plays, on every host.** It saves the phone's battery, and the phone does not cut the
  power. The Orba cannot tell a phone from a Mac, so the Mac does not charge it during music either. Charger off is
  the safe side of ADR 0005.
- **Always a USB audio device when a host is connected, as stock.** No gesture and no setup entry. The Orba is a
  USB device on every host; the charger stops only while a stream is open (F13), not while it is only connected.
  Frederik keeps F13 also if the Mac switches its sound to the Orba; M2 checks it, and we change F13 only if it is a
  problem in use.
- **No light while music plays, and no new gauge color.** The gauge pulses only while the charger is on
  (`play.c`, `battery_gauge`), so during music it stays steady by itself and keeps the level colors (yellow, red).
  A blue gauge would hide the low-battery warning; blue is also the room gauge and the lowest root octave.

## Open questions

1. ~~Room in flash~~: answered, A (the settings into sector 4).
2. ~~The music's level~~: answered, the host's volume sets the music.
3. ~~Always a USB audio device?~~: answered, always (as stock).
4. ~~A light while music plays?~~: answered, none; the battery gauge stays as it is.
5. ~~Charging from the phone~~: answered, no charging while music plays (F13).
