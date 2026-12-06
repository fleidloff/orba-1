# PRD 0026: 8-bit mode on pad 4

- Status: done, checked by Frederik on the Orba ("all perfect and super fun"), on
  `feat/prd-0026-8-bit-mode`; removed by [PRD 0028](0028-simpler-handpan.md): leads and 8-bit live in the looper
- Owner: Frederik
- Changes: [PRD 0018](0018-hand-drums.md) (the cajón hand drum on pad 8 goes; the band's cajón stays),
  [PRD 0007](0007-handpan-sounds.md) (the sound menu), [PRD 0010](0010-tak-from-below.md) (the tak and the side
  knock in 8-bit mode)
- Touches: `firmware/handpan/chip.c` and `chip.h` (new: the 8-bit voices), `firmware/handpan/drums.c` and `drums.h` (2 hand drums,
  the band's drums in 8-bit voices), `firmware/handpan/bass.c` and `bass.h` (the 8-bit bass), `firmware/handpan/play.c` (routing,
  the coin and the jump, the menu light), `firmware/handpan/controls.c` (if the sound menu changes), `tools/render_chip.c`
  (new: WAVs and checks), `tools/render_handdrum.c`, `tools/render_drums.c`, `tools/test_controls.c`,
  [docs/manual.md](../../../docs/manual.md), [README.md](../../../README.md), [docs/development.md](../../../docs/development.md),
  [architecture.md](../docs/architecture.md), `CLAUDE.md`

## Problem

All sounds of the Orba are acoustic: struck metal, wood and skin. There is no electronic sound. A chiptune sound in
the style of an old handheld game console is a different, playful instrument.

The 8 slots of the sound menu on pad 4 are all in use: 5 handpan sounds and 3 hand drums (PRD 0018).

## Goal

1. Sound 8 on pad 4 is "8-bit": the pads play a pulse-wave lead.
2. With 8-bit picked, the whole band is 8-bit: a wave-table bass and noise drums.
3. A knock on the side plays a coin sound. A knock from below plays a jump sound.

## Users

| User | Wants |
| --- | --- |
| Frederik | to play chiptune melodies on the Orba, with an 8-bit band, and change back with one tap |

## User stories

1. I hold "A" until the white flash and tap pad 4: the sound menu opens. I tap pad 8: a soft 8-bit note sounds. I tap
   "A": the menu closes.
2. I play the pads: each note is a bright pulse wave that decays in steps. A soft strike is quiet, a hard strike is
   loud.
3. I turn on the drums and the bass: the band plays its patterns with noise drums and a triangle bass.
4. I knock on the side of the Orba: a coin sound, two quick high notes. I knock from below: a jump sound, a quick
   rise in pitch.
5. I tap pad 1 in the sound menu: the handpan and the acoustic band come back.
6. I turn the Orba off and on. 8-bit is still picked.

## Scope

### In scope

- The 8-bit voices: pulse (lead, coin, jump, some drums), wave table (bass) and noise (drums), each with a volume
  envelope in 16 steps, as on the old consoles.
- Sound 8 on pad 4 is 8-bit. The cajón hand drum goes; djembe and conga stay on pads 6 and 7.
- In 8-bit mode: the band's drums and bass in 8-bit voices, the coin on a side knock, the jump on a tak.
- All menus, scales (also chromatic, scale 8), the root octaves and the chords with "A" work as with a handpan sound.

### Out of scope

- A second firmware. 8-bit is a sound of `orba`, as the hand drums are (PRD 0018).
- Copies of sounds or melodies from games. The coin and the jump are our own sounds in the 8-bit style.
- The name "Game Boy" in the README, the manual or the code. We say "8-bit".
- A menu for the 8-bit settings (duty cycle, envelope).
- New band patterns. The 8 patterns stay, only their voices change.

## How it works

A proposal; M1 sets the numbers by ear.

- **Lead:** a band-limited pulse wave (PolyBLEP: each edge is rounded over 2 samples, so high notes have no harsh
  aliasing), duty cycle 50 % (Frederik's pick in M1). The strength sets the start volume
  (1 to 15). The volume falls one step at a time, every 70 ms (M2), as a console envelope. A hard strike starts
  sharp and glides to the note, as the handpan's glide (PRD 0016: 12 cents × strength², 40 ms). No resonance, no
  variation, no tick.
- **Bass:** a 32-step, 4-bit wave table with a triangle. It plays the band's bass line (PRD 0021 when a hand drum is
  not picked: the same line as with a handpan sound).
- **Drums:** each band instrument gets an 8-bit voice. Built (M2): cajón bass → kick (a triangle that falls from 160 to
  45 Hz), cajón slap → snare (noise clocked at 9 kHz), hand drum → tom (a triangle from 220 to 130 Hz), shaker →
  short white noise, wood block → a short pulse blip, rim → a short click of noise. Each pattern is within 1.5 dB(A)
  of the hand percussion.
- **Noise:** a 15-bit linear feedback shift register, clocked at a rate that sets the color (high for a hat, low for a
  snare).
- **All pulse voices are band-limited:** the lead, the drum pulses, the coin and the jump.
- **Coin:** two square notes about a fourth apart (proposal B5 then E6), the first about 60 ms, the second with a
  decay of about 400 ms.
- **Jump:** a square note that rises about an octave in about 150 ms, then stops.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Pad 4's sound menu: pad 8 picks 8-bit. Pads 1 to 5 stay the handpan sounds, pads 6 and 7 the djembe and the conga. A saved `ctl.sound` of 7 (the cajón) now means 8-bit: no migration. In the menu, pad 8 glows pale green (proposal 120, 255, 40; Frederik sets it by eye in M3), dim when not picked, as the other sounds. A played 8-bit note lights amber. |
| F2 | With 8-bit picked, a pad or "A" plays an 8-bit lead note at the pitch the handpan would play (scale, root, octave, chromatic, chords). |
| F3 | The lead's volume follows the strength in 16 steps, and the note decays in steps. A damped pad stops its note, as with the handpan. |
| F4 | The 8-bit voices live in `chip.c` (portable C). `tools/render_chip.c` renders WAVs and checks them: pitch within 3 cents, the level of each step, no clipping. On the highest lead note (MIDI 98, D7), the aliasing is at least 15 dB under that of a plain pulse (M1: 15.6 dB at 50 %, 17.3 dB at 25 %; the proposal was 20). The levels against the acoustic sounds within 3 dB(A). |
| F5 | With 8-bit picked, the band's bass plays the 8-bit bass and the band's drums play 8-bit drum voices, in the same 8 patterns, with the same variations (PRD 0005). |
| F6 | With 8-bit picked, a side knock plays the coin and a knock from below plays the jump. Their level follows the strength of the knock. With any other sound, the side knock and the tak stay as today. |
| F7 | A new pick of 8-bit in the sound menu plays a soft 8-bit note, as a new handpan sound plays a soft Ding. |
| F8 | The cajón hand drum goes from `hand_defs`. The band's cajón stays: `render_drums` gives the same sound as before for all 8 patterns with a handpan sound. |
| F9 | The room and the vibration work in 8-bit mode as with a handpan sound. The ambience is on and off as set, but lo-fi (F15). |
| F15 | With 8-bit picked, the ambience (drones and natural sounds) is lo-fi: each value held 6 samples (8 kHz) and rounded to steps of 1/8 of its recent peak (300 ms fall), trimmed by −0.45 dB for the rounding noise, so it stays as loud as the plain sound (within 1.5 dB(A)) and follows the fades and how loud you play. With the other sounds, the ambience stays as today. |
| F14 | With 8-bit picked, the rain stick is the "pentatonic sparkle": each grain of the tilt model (PRD 0024, unchanged) that starts a note is a short pulse blip (50 %, 30–80 ms in volume steps) on a random tone of the scale, 2 octaves above the key (folded below MIDI 96). A slight tilt plays a few soft notes, like a music box; upside down a fast shimmer (about 22 notes a second). While the band plays, a note starts only on a 32nd of its clock (at most one a 32nd: 12 a second at 90 BPM); alone, the notes are free. Upside down as loud as the rain, within 3 dB(A). Off on scale 8, as the rain. With the other sounds the rain stick stays as today. |
| F10 | The audio load stays below 40 % (ADR 0007) in the busy case: the 8-bit band, the ambience, the room and fast playing. |
| F11 | `orba` fits in 64 KB with at least 512 bytes free. The PRD records the bytes that 8-bit costs. |
| F12 | The manual, the README and the development guide name 8-bit on pad 8, the coin and the jump, and no longer the cajón hand drum. |
| F13 | The 8-bit lead has the pitch glide of PRD 0016 on hard strikes. It has no resonance, no strike variation (PRD 0016) and no metal tick (PRD 0020): two equal strikes are equally loud, at the same pitch. The 8-bit bass and drums have no glide. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F4: `chip.c` and `render_chip`: lead (25 % and 50 %), bass, drum voices, coin, jump, a groove with the band pattern 4 | the checks pass; Frederik listens to the WAVs in `build/host/chip/` and picks the duty cycle |
| M2 | F1–F3, F5–F9, F11–F15 in `orba` and `play` | all host checks pass; `orba` builds with F11 |
| M3 | Frederik plays `play`: 8-bit lead, the 8-bit band, coin and jump, the sound menu, then the busy case | F10 in the log; how it feels |

## Decision records

Taken with Frederik:

- **8-bit is a sound of `orba`, not a second firmware.** It shares all the daily-use code and changes with one tap. It
  fits: `orba` is 51,896 bytes of 64 KB (ADR 0011), and pulse and noise voices use less audio load than the modal
  handpan voices that they replace.
- **8-bit takes pad 8; the cajón hand drum goes.** Djembe and conga stay on pads 6 and 7. The band's cajón is a
  different voice and stays.
- **The whole band follows the 8-bit pick**: the bass and the drums change with it.
- **A side knock is the coin, a knock from below is the jump**, only in 8-bit mode.
- **Our own sounds, called "8-bit"**: no sounds copied from games, and no console trade name in the public repo.
- **4 lead voices**, not the 2 pulse channels of a console: chords with "A" and fast playing need them. A fifth note
  stops the oldest one.
- **The room and the ambience stay as set** in 8-bit mode: the player turns them on and off with pads 8 and 3, as with
  any sound. Asked again later the same day: the room stays (Frederik). A note echo as on old consoles (each lead
  note again at half and a quarter volume, on the band's clock) was offered as the alternative if the reverb sounds
  too soft in 8-bit on the Orba (test 1).
- **The ambience is lo-fi in 8-bit mode** (Frederik): the smallest change, easy to check, no new logic
  (F15). 8-bit drones (arpeggio, pulse-width pads) and 8-bit natural sounds were offered and not taken. Pads that
  follow the lead (a chord on top of the bass) are an idea for a PRD of their own: they need rules for when and which
  chord, per scale.
- ~~**The rain stick stays as today** in 8-bit mode~~ (changed the same day, below).
- **The rain stick is an 8-bit "pentatonic sparkle"** (Frederik, in a side chat; it replaces the decision
  above): notes of the scale in place of grains, in tune with the band; the tilt model of PRD 0024 stays (F14). After the WAVs, Frederik: "it fits better than the
  rainstick".
- **The sparkle is quantized to 32nds while the band plays, free alone** (Frederik): every note sits in
  the groove; upside down it becomes a fast arpeggio of the scale. 16ths would make the shimmer a slow melody.
- **The lead keeps the glide on hard strikes** (PRD 0016), like a console's pitch sweep. Resonance, strike variation
  and the metal tick are off: a console plays each note the same.
- **The lead's duty cycle is 50 %** (M1, Frederik): the square's odd overtones are round and calm, and fit the
  handpan better than the nasal 25 %. M3 checks the low notes on the speaker, where the square's strong
  fundamental is lost; if they are too weak there, 25 % or 37.5 % is a one-line change.
- **Band-limited pulses, no plain pulse in M1:** the softer edges fit the relaxed style of the handpan. The harsh
  aliasing of the old consoles is not wanted.
- **Pad 8 has its own color in the sound menu:** a pale green, like an old handheld screen. In play mode a played
  note stays amber, as with every sound (experiment PRD 0012).

## Open questions

None.

## Progress

| M | Result |
| --- | --- |
| M1 | `firmware/handpan/chip.c`: pulse with PolyBLEP, 4-bit triangle, 15-bit LFSR noise, 15 volume steps (a 1 ms level smoothing, so a step does not click), a pitch that moves to a target per 64 samples. `tools/render_chip.c`: pitch D2..D7 within 0.07 cents, steps within 0.08 dB, aliasing at D7 15.6 dB (50 %) and 17.3 dB (25 %) under a plain pulse, 29–30 dB under the harmonics. F4's 20 dB not reached: set to 15 dB. WAVs in `build/host/chip/`: `lead_25_then_50.wav` (the duty pick), `lead.wav`, `bass_4.wav`, `drums_4.wav`, `drums_8.wav`, `coin_jump.wav`, `groove.wav` and `groove_handpan.wav`. Frederik picked 50 % |
| M2 | In `orba` and `play`: `handpan_sound(HANDPAN_CHIP)` sets `chip_on`; the notes play 4 lead voices (oldest stops), damp and choke as the handpan; the coin (B5, E6) and the jump (G4 up an octave); the bass and the band's drums in 8-bit; the cajón hand drum went; pad 8 pale green in the sound menu. Levels set by A-weighted rms: a hard note 0.2 dB(A) from the handpan, each drum pattern within 1.4 dB(A), the bass 1.5 dB(A), the coin 0.1 dB(A) from the side knock, the jump 0.2 dB(A) from the tak. The band and the handpan with a handpan sound: the WAVs of `render_drums` and `render_handpan` byte for byte as on `main` (F8). All 14 host checks pass, `make -C firmware/handpan` passes. `orba` 53,900 bytes, 11,636 free (8-bit costs about 2 KB); `play` 54,408. Not on the Orba yet: the load (F10), the feel |
| M2 | F14, the sparkle: `rainstick.c` plays 4 pulse voices while `chip_on`, at 0.025 notes a grain (22 a second upside down, 3.6 at 100 degrees), on the scale 2 octaves above the key (`rainstick_key`, set with the bass key). `render_rainstick`: upside down 0.0 dB(A) against the rain, 135 degrees 8.4 dB(A) and 100 degrees 14.7 dB(A) under upside down, peak 0.053; with a handpan sound the rain again (no pitch), the acoustic WAVs byte for byte as on `main`. WAVs: `build/host/rainstick/sparkle_slight_tilt.wav`, `sparkle_mid_tilt.wav`, `sparkle_upside_down.wav`, `sparkle_groove.wav` (over the 8-bit band). `orba` 54,444 bytes |
| M2 | F14, quantized: `spark_due` reads `drums_position()`; with the band a note may start only in the block where a 32nd begins (up to 1.3 ms early), with the chance of the notes in one 32nd (measured length), up to 1. `render_rainstick` (with `-DSPARK_TRACE=spark_trace`): the flip alone 96 notes, with the band at 90 BPM 51 notes, all on a 32nd. `sparkle_groove.wav` now renders the rain and the band together from the band start (16 s) |
| M2 | F15, the lo-fi ambience: `ambience_render` renders into a block of its own while `chip_on`, then holds and rounds it. `render_ambience`: each of the 8 sounds within 1.0 dB(A) of the plain one (fireside +1.0, night −0.6, the others within 0.3), the rounding 16 dB (drips) to 26 dB (overtone) under the sound, each value held 4 samples, the same in blocks of 64 and 37; the plain WAVs byte for byte as on `main`. WAVs: `build/host/ambience/<k>_<name>_lofi.wav`. The level check allows 1.5 dB(A) for the fireside's crackles |
| M2 | F15 stronger, after the WAVs (Frederik: "not very audible ... the sounds are lofi already kind of"): held 6 samples (8 kHz, was 12) and 1/8 of the peak (was 1/12); rounding toward zero tried and dropped (the levels spread to −1.9 dB). The rounding noise raised the level (fireside +1.8 dB(A)), so the output is trimmed by 0.95: each sound −0.7 to +0.3 dB(A), the fireside +1.3; the rounding 13 dB (drips) to 22 dB (overtone) under the sound, about 4 dB more than before. Frederik, after the WAVs: "now it's nice" |
| M3 | Test 1 on the Orba: F10 met (25.0 % of 40 %), all by ear as wanted, nothing to change. PRD done |

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` (image 30) | M3: F1–F3, F5–F7, F9, F10, F13–F15 | On the Mac: Vol+ at power-on (DFU), `dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin`. Hold "A" until the white flash, tap pad 4: is pad 8 pale green and easy to tell from amber and wood? Tap pad 8 (a soft 8-bit note), tap "A". Play 2 minutes on the speaker: soft and hard strikes, chords with "A", damps, fast runs (more than 4 notes: the oldest stops); low notes at D2 and D3 (pad 6 to move the root): are they loud enough on the speaker at 50 %? Knock on the side (the coin) and from below (the jump), soft and hard. Turn the Orba over: slowly past the side (a few soft notes), then upside down (the shimmer); once more with the band playing (the notes on 32nds). Turn on a drone (pad 3), then a natural sound: lo-fi, as loud as before? The room (pad 8) at a high mix: does the reverb suit the 8-bit lead? Turn on drums and bass (patterns 4, then 8), play along 1 minute. Headphones 1 minute. Then the busy case for 1 minute: drums 8, bass 8, a drone, the room at 100 %, many hard notes and chords. Tap pad 1 in the sound menu: the handpan and the acoustic band come back. **End on the Mac:** Vol+ and Vol− held 2 s, then `python3 tools/read_status.py`, **then** `dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin` (orba clears the log) | `isr_max_cycles` under 115,200 (40 %); `audio_err` 0; the parts of the slowest block; `debug[7]` side knocks and `debug[42]` taks counted; `debug[19]` above 5 % (the band ran). Frederik: the lead by ear (level, the steps, the glide), the low notes on the speaker, the band's balance, the coin and the jump (level, fun), the menu color, clicks. **Result:** 276 s, 676 touches, 22 side knocks (coin), 26 taks (jump), 3 rains each way. Audio load at most **25.0 %** (limit 40 %; the acoustic busy case 37.4 %), the slowest block an ambience crossfade (15.7 %); each part at most: ambience 15.7 %, handpan and rain 12.8 %, room 7.3 %, drums and bass 7.0 %. No audio error, no crash, no CapSense error; touch to sound 4.0 ms on average, 5.5 ms at most; longest main-loop pass 1.8 ms. Frederik: "It's all perfect and super fun. Nothing to change from my end. Looking forward to jamming with it." Then `orba` flashed for daily use |

