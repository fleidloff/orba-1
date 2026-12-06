# orba-1

Our own firmware for the Artiphon Orba 1. The goal is a 9-note handpan with drums, bass and natural ambience (the first
goal was an acoustic metronome). Artiphon ended support in 2025. The Orba has an STM32F730 (USB, audio, power), an ESP32 (Bluetooth) and a Cypress CY8C (pads).
The research is in [PRD 0001](spec/handpan/prds/0001-own-firmware-on-the-orba-1.md); what we still must learn (next) in
[PRD 0002](spec/handpan/prds/0002-learn-the-rest-of-the-hardware.md); the handpan in
[PRD 0003](spec/handpan/prds/0003-handpan-with-9-notes.md); daily use (power, lifecycle) in
[PRD 0004](spec/handpan/prds/0004-daily-use-power-and-lifecycle.md); a band that never plays the same bar twice in
[PRD 0005](spec/handpan/prds/0005-band-variations.md); the opening tap of a menu toggles its sound in
[PRD 0006](spec/handpan/prds/0006-menu-entry-toggles.md); 8 sounds for the handpan (probably pad 4) in
[PRD 0007](spec/handpan/prds/0007-handpan-sounds.md); 4 drones in the ambience menu (pad 3 since PRD 0009) in
[PRD 0008](spec/handpan/prds/0008-drones.md); a new pad layout without a play button (drums or bass on = the band plays) in
[PRD 0009](spec/handpan/prds/0009-pad-layout-without-play.md); a tak for a knock from below in
[PRD 0010](spec/handpan/prds/0010-tak-from-below.md); a rain stick when you turn the Orba over in
[PRD 0011](spec/handpan/prds/0011-rain-stick.md); battery gauge colors (level by color, a pulse while charging) in
[PRD 0012](spec/handpan/prds/0012-battery-gauge-colors.md); chords with "A" (a pad opens setup only after "A" is damped) in [PRD 0013](spec/handpan/prds/0013-chord-with-a.md);
a third root octave (D2 to D5, a tap changes the octave, white on each D) in [PRD 0014](spec/handpan/prds/0014-third-root-octave.md);
a true battery reading (ours read 7 % low: 4 LEDs for a full battery; it charges while off), done, in [PRD 0015](spec/handpan/prds/0015-battery-reading.md);
a livelier handpan (resonance between notes, a little variation at each strike, a pitch glide on hard strikes), done, in [PRD 0016](spec/handpan/prds/0016-livelier-handpan.md);
other tilt and roll gestures, still an idea, in [experiment PRD 0005](spec/handpan/experiment-prds/0005-tilt-and-roll-gestures.md);
less hiss in headphones, parked after a failed try on `feat/prd-0008-less-hiss`, in
[experiment PRD 0006](spec/handpan/experiment-prds/0006-less-hiss-in-headphones.md);
a marble maze as a second firmware, parked after tests on `feat/prd-0016-maze` (not as fun as hoped), in
[experiment PRD 0007](spec/handpan/experiment-prds/0007-marble-maze.md);
a natural damp (the high partials stop first), parked after the WAVs on `feat/prd-0018-0019-damp-and-speaker`
(hardly audible), in [experiment PRD 0008](spec/handpan/experiment-prds/0008-natural-damp.md);
low notes on the speaker (harmonics of the low band), parked after the WAVs on the same branch (the band at D2
distorts, and the flash was full), in [experiment PRD 0009](spec/handpan/experiment-prds/0009-low-notes-on-the-speaker.md);
a hand drum on the whole surface, tested with the test image `probe_drum` (Frederik: "I would keep it"), in
[experiment PRD 0010](spec/handpan/experiment-prds/0010-hand-drum.md); 3 hand drums on pad 4 (5 handpan sounds stay, ADR 0009,
no more echo in the room), done, in [PRD 0018](spec/handpan/prds/0018-hand-drums.md); the soft pad (drone 3) as loud as
the other drones (same rms, but 8–10 dB quieter by ear), done, in [PRD 0019](spec/handpan/prds/0019-soft-pad-loud-enough.md);
metal on hard strikes (a subtle contact tick, handpan and steel pan only; the sparkle of the note not needed), done, in
[PRD 0020](spec/handpan/prds/0020-metal-on-hard-strikes.md);
the band's bass with a hand drum (low roots, high notes, a walk through the scale every 2 bars; the bass now in the room), done, in
[PRD 0021](spec/handpan/prds/0021-bass-with-a-hand-drum.md); a README with a quick start, a player's manual, the
reverse-engineering story and a development guide for forks, to prepare the public release, done, in [PRD 0022](spec/handpan/prds/0022-readme-and-guides.md);
chromatic mode (a major outer ring from the root, the inner ring a semitone down, tilt for an octave; scale 8 in place of
Phrygian), tested with the test image `probe_chromatic` on `feat/exp-0011-chromatic`, in [experiment PRD 0011](spec/handpan/experiment-prds/0011-chromatic-mode.md);
chromatic mode in the daily firmware (the rain stick stays; LTO for the main loop, ADR 0010), done, checked by Frederik on the Orba (pad 4 on the root, the Ding a fourth below, no rain stick on scale 8), removed by PRD 0028, in [PRD 0023](spec/handpan/prds/0023-chromatic-mode.md);
the rain stick follows the tilt (it starts at 95°, a slight tilt a slow, quiet trickle of about 25 s, upside down the
full rain of 5 s), done, checked by Frederik on the Orba, in [PRD 0024](spec/handpan/prds/0024-rain-stick-follows-the-tilt.md);
USB audio in to jam along with music (the Orba as a USB speaker, as stock; settings in flash sector 4, ADR 0011; `usb_poll` follows PC2, not PA9), done, checked by Frederik on the Orba, in
[PRD 0025](spec/handpan/prds/0025-usb-audio-in.md);
rainbow notes (a played pad lights in a color that moves 6° a note), parked after test 1 (the colors make it harder to
tell play mode from a menu); in its place a played note and a drum tone light amber, the drum bass purple, done,
checked by Frederik on the Orba, in [experiment PRD 0012](spec/handpan/experiment-prds/0012-rainbow-notes.md);
8-bit mode (sound 8 on pad 4 in place of the cajón hand drum: a pulse lead, an 8-bit band, a coin on a side knock, a
jump from below, a sparkle rain stick on 32nds, a lo-fi ambience), done, checked by Frederik on the Orba, removed by PRD 0028, in [PRD 0026](spec/handpan/prds/0026-8-bit-mode.md);
amber hand drum strokes (the bass amber on all pads in place of purple; the slap stays white), done, checked by Frederik on the Orba, in
[PRD 0027](spec/handpan/prds/0027-amber-drum-strokes.md);
a simpler handpan (no chromatic mode, no 8-bit: leads and 8-bit live in the looper; Mixolydian, the scales from
bright to dark; the cajón back on pad 8), done, checked by Frederik on the Orba (`orba` 51,356 bytes of 64 KB), in [PRD 0028](spec/handpan/prds/0028-simpler-handpan.md);
a web page with the manual and an installer for all our firmwares (WebUSB DFU from a phone or a computer), still an
idea, in [experiment PRD 0014](spec/handpan/experiment-prds/0014-web-installer-and-manual.md).

**The second firmware:** Frederik goes on with the looper in `firmware/looper` ("A" is the loop button
as on a looper pedal; drums, bass, keys, lead in 8-bit sounds), with its own specs in `spec/looper/`. Its status, commands
and rules: [firmware/looper/CLAUDE.md](firmware/looper/CLAUDE.md). It began as
[experiment PRD 0013](spec/handpan/experiment-prds/0013-looper.md).

**Where we are:** PRDs 0004 (daily use), 0005 (band variations) and 0006 (menu toggles) are done,
checked by Frederik on the Orba. PRD 0008 (drones) is done too, checked by Frederik on the
Orba. PRD 0010 (tak from below) is done too, checked by Frederik on the Orba. PRD 0009
(pad layout) is done too, checked by Frederik on the Orba. PRD 0011 (rain stick) is done too, checked by
Frederik on the Orba, on `feat/prd-0011-rain-stick`. PRD 0007 (8 handpan sounds on pad 4) is done too, checked by Frederik on the Orba, on
`feat/prd-0007-handpan-sounds`. PRD 0012 (battery gauge colors) is done too, checked by Frederik on the
Orba (green and the USB pulse; yellow and red not seen yet), on `feat/prd-0012-battery-gauge-colors`. PRD 0013
(chords with "A") is done too, checked by Frederik on the Orba, on `feat/prd-0013-chord-with-a`.
PRD 0014 (a third root octave, D2 to D5) is done too, checked by Frederik on the Orba, on `feat/prd-0014-third-root-octave`. PRD 0015 (a true battery reading: a full cell reads 4.17–4.19 V, the gauge shows 8) is done too, checked by Frederik in daily use, on `feat/prd-0015-battery-reading`. PRD 0016 (a livelier handpan: resonance, subtle strike variation, pitch glide) is done too, checked by Frederik on the Orba, on `feat/prd-0016-livelier-handpan` (audio load 35.7 % of 40 %). PRD 0018 (3 hand drums on pad 4: djembe, conga, cajón; the room's echo went for flash) is done too, checked by Frederik on the Orba, on `feat/prd-0018-hand-drums` (busy case 36.1 % of 40 %, `orba` 1,268 bytes of flash free). PRD 0019 (the soft pad as loud as the other drones by ear) is done too, checked by Frederik on the
Orba, on `feat/prd-0019-soft-pad` (`orba` 1,280 bytes of flash free). PRD 0021 (the band's bass with a hand drum: low roots, high notes, a walk through the scale; the bass in the room)
is done too, checked by Frederik on the Orba, on `feat/prd-0021-bass-with-a-hand-drum` (`orba` 608 bytes of
flash free with PRD 0020; the busy case not measured). PRD 0020 (a contact tick on hard strikes, handpan
and steel pan, 19 dB under the note) is done too, checked by Frederik on the Orba, on
`feat/prd-0020-metal-on-hard-strikes` (busy case 36.4 % of 40 %, `orba` 1,068 bytes of flash free). PRD 0022 (README,
license, manual, the story, the development guide; repo still private) is done too, on
`feat/prd-0022-readme-and-guides`; Frederik waived the checks by hand. PRD 0025 (USB audio in: the Orba as a USB speaker for the phone or the Mac) is done too, checked by Frederik on the Orba, on `feat/prd-0025-usb-audio-in` (busy case with music 37.4 % of 40 %, `orba` 51,896 bytes of 64 KB; F13 to check in daily use with a battery under 3.92 V). PRD 0026 (8-bit mode on pad 8 of the sound menu) is done too, checked by Frederik on the Orba ("all perfect and super fun"), on `feat/prd-0026-8-bit-mode` (load 25.0 % of 40 %, `orba` 55,012 bytes of 64 KB).

## Read first

- [spec/handpan/docs/architecture.md](spec/handpan/docs/architecture.md): how our firmware is built, the rules for new code, and the
  gaps before a firmware for daily use.
- [spec/hardware/hardware.md](spec/hardware/hardware.md): chips, pins, registers, DFU, the development loop, backups.
- [spec/hardware/reverse-engineering.md](spec/hardware/reverse-engineering.md): how we found it, mistakes, tools, the stock
  function map.
- [README.md](README.md) and [docs/](docs/): for people outside the project: the quick start, the player's
  [manual](docs/manual.md), the story ([how-we-did-it.md](docs/how-we-did-it.md)) and the
  [development guide](docs/development.md). Update the manual when a control changes.
- [spec/handpan/prds/](spec/handpan/prds/): what the product does, one PRD per feature.
- [spec/handpan/adrs/](spec/handpan/adrs/): the decisions so far (0005, 0009, 0010 and 0011 accepted, the others "proposed", for Frederik's review).

## Commands

```bash
python3 tools/extract_stock_fw.py   # stock firmware from /Applications/Orba.app into build/stock/
make -C firmware/handpan                    # build/fw/orba.bin (daily), play.bin (test), ... (arm-none-eabi-gcc from Homebrew)
python3 tools/read_status.py        # status block and test log of our image, over DFU
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -DBAND_TRACE=band_trace -Ifirmware/handpan -Ifirmware/shared tools/render_drums.c \
  firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_drums -lm \
  && build/host/render_drums   # band and its variations (PRD 0005), the bass with a hand drum (PRD 0021), checks
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_handpan.c firmware/handpan/handpan.c \
  firmware/shared/modal.c -o build/host/render_handpan && build/host/render_handpan   # handpan and its 8 sounds (PRD 0007) as WAVs in build/host/handpan/, checks
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_ambience.c firmware/handpan/ambience.c \
  firmware/shared/modal.c -o build/host/render_ambience -lm && build/host/render_ambience   # drones and ambience WAVs, checks (M8, PRD 0008)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_room.c firmware/handpan/room.c \
  firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_room -lm && build/host/render_room   # room WAVs, checks (M9)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_touch.c firmware/shared/touch.c \
  -o build/host/test_touch && build/host/test_touch   # touch logic check (PRD 0003, F12)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_bump.c firmware/shared/bump.c \
  -o build/host/test_bump && build/host/test_bump   # bump detection check (PRD 0003, F12)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_controls.c firmware/handpan/controls.c \
  firmware/shared/touch.c firmware/shared/dial.c -o build/host/test_controls -lm && build/host/test_controls   # play, setup, dial (M5, M6)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_dial.c firmware/shared/dial.c \
  -o build/host/test_dial -lm && build/host/test_dial   # dial angle and steps, with the recorded slide (M6)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_daily.c firmware/shared/daily.c \
  -o build/host/test_daily && build/host/test_daily   # power button, auto-off, low battery, gauge (PRD 0004, F10)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_rainstick.c firmware/handpan/rainstick.c \
  firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_rainstick -lm \
  && build/host/render_rainstick   # rain stick WAVs in build/host/rainstick/, checks (PRD 0011)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_handdrum.c \
  firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_handdrum \
  && build/host/render_handdrum   # the 3 hand drums and grooves with the bass as WAVs in build/host/handdrum/, checks (PRD 0018, 0021)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_handdrum.c firmware/handpan/handdrum.c \
  firmware/shared/touch.c -o build/host/test_handdrum && build/host/test_handdrum   # hand drum strokes, replay of test 1j (PRD 0018)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_usb.c firmware/handpan/uac.c \
  -o build/host/test_usb -lm && build/host/test_usb   # USB audio in: descriptors, volume, feedback and ring buffer (PRD 0025)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_sample.c firmware/handpan/ambience.c \
  firmware/handpan/room.c firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_sample -lm \
  && build/host/render_sample && rm -f docs/orba-sample.m4a \
  && afconvert -f m4af -d aac -b 128000 build/host/sample.wav docs/orba-sample.m4a   # the README's sound sample (PRD 0022)
```

Flash, read the status block, flash `orba` back, or restore stock:
[hardware.md, Development loop](spec/hardware/hardware.md#development-loop).

The disassembly tools (`tools/re/`, Capstone and Ghidra) are described in
[spec/hardware/hardware.md](spec/hardware/hardware.md#reverse-engineering-tools).

## Hard rules

- `firmware/shared/` is used by both firmwares. After a change there, build both and run the host checks of both.
- Never commit Artiphon's firmware or tools. They stay in `build/stock/` (git-ignored).
- Never write option bytes. A wrong write can lock the chip for good. Never send the stock serial commands `?` or
  `w` (they write option bytes or the W25Q40).
- DFU: Frederik holds Vol+ at power-on. Our test images end with `enter_dfu`, so the status block can be read back;
  the daily image `orba` never does.
- `orba` (`build/fw/orba.bin`) is the firmware on Frederik's Orba. After a session with a test
  image, flash `orba` back. Restore stock (`build/device/stock_flash64.bin`) only when Frederik asks, or when `orba`
  does not start.
- Our firmware must keep the battery safe: the charger stays off unless `power_task` runs the stock rule
  ([ADR 0005](spec/handpan/adrs/0005-charger-off-unless-the-stock-rule-runs.md)).
- Every flash plan has a way back to stock 0.15.13.
- Commits: Conventional Commits with scope (`feat(scope): ...`). Branch from `main`.
- When Frederik is away and a decision is unclear: take it and write an ADR with status "proposed".

## Spec workflow

- `spec/handpan/prds/`: product requirement documents, one per feature. Copy `spec/handpan/prds/0000-template.md` to the next free
  number.
- Frederik checks each PRD before he starts the next and never leaves two unchecked. When a new PRD starts, set the
  status of the one before to "done, checked by Frederik".
- No dates in code, docs or specs: git records when a change happened.
- `spec/handpan/experiment-prds/`: research PRDs for ideas not built yet, numbered on their own. Template:
  `spec/handpan/experiment-prds/0000-template.md`.
- `spec/handpan/adrs/`: architecture decision records. Copy `spec/handpan/adrs/0000-template.md` to the next free number.
- `spec/handpan/docs/`, `spec/looper/docs/` and `spec/hardware/`: living docs. Update them when the architecture or a
  rule changes.
- `spec/looper/`: the same for the looper (`firmware/looper`): `prds/`, `adrs/`, `docs/`, numbered on their own ("looper PRD
  0001"). The hardware is in `spec/hardware/` for both firmwares.
- `README.md` and `docs/` (`manual.md` for players, `development.md` for forks, `how-we-did-it.md`): update them in
  the same branch as every change, whenever the change makes them wrong or incomplete (a feature, a gesture, a
  menu, a color, a command, a file, a rule). A PRD lists them under "Touches" and in its requirements.
