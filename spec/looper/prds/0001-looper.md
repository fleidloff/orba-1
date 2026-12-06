# Looper PRD 0001: Looper, a second firmware

- Status: done, checked by Frederik in daily use of `looper`. Test 1a on the Orba: the loop, the overdubs, the saved loop, undo and the tilt work
  (Frederik: "it works sooooo nice!"); the WAVs by ear (M2) and test 2 (M5) waived. Was
  [experiment PRD 0013](../../handpan/experiment-prds/0013-looper.md); moved to `spec/looper/` when Frederik
  chose to go on with `firmware/looper`
- Owner: Frederik
- Builds on: the second firmware in `firmware/looper` of [experiment PRD 0007](../../handpan/experiment-prds/0007-marble-maze.md) (on
  `feat/prd-0016-maze`, not on main), the 8-bit voices of [PRD 0026](../../handpan/prds/0026-8-bit-mode.md) (`chip.c`), the
  zig-zag of [PRD 0003](../../handpan/prds/0003-handpan-with-9-notes.md), the root and the tempo of
  [PRD 0014](../../handpan/prds/0014-third-root-octave.md) and PRD 0003, the zones and the tilt octave of
  [PRD 0023](../../handpan/prds/0023-chromatic-mode.md), the click of the band (`drums.c`), the daily-use basics of
  [PRD 0004](../../handpan/prds/0004-daily-use-power-and-lifecycle.md), the flash test of sector 4 in
  [ADR 0011](../../handpan/adrs/0011-settings-in-flash-sector-4.md)
- Changes: nothing in `firmware/handpan`. A second firmware next to it.
- Changed by: [looper PRD 0002](0002-sounds-and-grooves.md) ("A" + pad 1–4 opens the instrument's menu; the saved
  block version 2) and [looper PRD 0003](0003-eight-patterns.md) (pad 8 opens the pattern menu; 8 patterns saved in
  2 slots of 64 KB)
- Would touch (first guess): `firmware/looper` (new: Makefile, `link.ld`, copies of the shared modules, `loop.c` the
  main loop, `looper.c/h` the loop and its states, `keys.c/h` the chords, `voices.c/h` the 4 instruments,
  `store.c/h` the saved loop in flash sector 5, `probe_store.c` its flash test),
  `tools/test_looper.c`, `tools/render_looper.c` (new), `tools/read_status.py` (the new image numbers),
  [architecture.md](../../handpan/docs/architecture.md) and [hardware.md](../../hardware/hardware.md#development-loop) (two firmwares),
  `firmware/looper/CLAUDE.md` (commands). README and `docs/` only when the looper is released.

## Problem

Our firmware is a handpan with a band that plays patterns. Frederik cannot make his own song on the Orba: he cannot
record a drum beat, add a bass line and chords over it, and play a lead on top. A looper pedal (one button: record,
play, overdub, stop, undo) does this with a guitar. The Orba has a center pad "A" that can be that button. The
concept is in [Appendix: the concept](#appendix-the-concept-frederik).

## Goal

1. A second firmware: a looper. "A" is the loop button. Pads 1–8 play one of 4 instruments: drums, bass, keys
   (chords) or lead. All in 8-bit sounds.
2. Frederik builds a song of drums, bass, chords and lead in a few minutes, by ear, without a phone.
3. The handpan firmware (`firmware/handpan`) does not change. Frederik flashes the one he wants.
4. If it is fun: a PRD for daily use, maybe shared code with `firmware/handpan`. If not: parked.

## Users

| User | Wants |
| --- | --- |
| Frederik | to sketch a song idea on the Orba he carries anyway, in one or two minutes |

## User stories

1. I hold "A" until the white flash and tap pad 1: drums. I tap "A": all pads are red, and I hear a click on each
   beat. I wait two clicks, then play a kick on pad 4 and a snare on pad 5 for 2 bars. I tap "A" on the next
   beat 1. All pads turn green, and my beat plays back, on the 16ths.
2. I hold "A" and tap pad 2: bass. I tap "A" (red: overdub) and play a bass line. I tilt the Orba away from me for
   a high note. I tap "A" (green: play). The bass loops with the drums.
3. I pick keys (pad 3). Each pad plays the chord of its note in the scale. I tilt the Orba to the right while I
   tap: the chord gets its seventh. I overdub 4 chords.
4. The chords sound wrong. I hold "A" past the white flash until the pads are red, and let go: the last overdub is
   gone.
5. I tap "A" twice fast: the loop stops. I tap "A" once: it plays again from its start.
6. I turn the Orba off. The next day I turn it on: the pads are dim green. I tap "A", and my song plays.

## Scope

### In scope

- The folder `firmware/looper`, with its own Makefile and build output `build/fw2/`, as in experiment PRD 0007. It
  copies the modules it needs from `firmware/handpan`. No shared code (Frederik).
- A test image (ends in DFU, for the status block) and a daily image (no end, watchdog, crash restart).
- The daily-use basics, copied: power button, auto-off, battery gauge, the charger rule of
  [ADR 0005](../../handpan/adrs/0005-charger-off-unless-the-stock-rule-runs.md), volume buttons, speaker and headphones.
- The loop button on "A" ([The loop](#the-loop)).
- 4 instruments on pads 1–8 ([Instruments](#instruments)), picked with "A" held.
- 8 scales, the root and the tempo ([Setup](#setup-a-held)).
- The tilt: an octave on bass and lead, 8 chord changes on keys ([Tilt](#tilt)).
- Clear the whole loop: double tap "A", hold the second tap, release after 1.2 s (0.8 s before
  [looper PRD 0006](0006-calmer-long-press.md)).
- The loop survives power-off: saved in flash sector 5 when the Orba turns off, back in the stop state at the next
  start ([Memory](#memory)). If sector 5 does not work, the looper saves nothing (Frederik: "that's fine").
- Host checks: the loop states, the quantization, the loop length, the chords; the sounds as WAVs.

### Out of scope

- Shared code between `firmware/handpan` and `firmware/looper`.
- More than one saved loop.
- Redo after undo.
- More than one loop (songs, scenes), a loop per instrument, mute or volume per instrument.
- The room (reverb), the ambience, the rain stick, the knocks, USB audio in, MIDI.
- Changes to `firmware/handpan`.

## How it works

First guess. The milestones set the numbers.

### The pads

As in our firmware: pad 1 is at the top right, the pads go clockwise around "A". The 8 notes of the scale go up in
the zig-zag: pad 4, 5, 3, 6, 2, 7, 1, 8. Pad 4 is the root, pad 8 the octave. "A" plays no note.

### The loop

"A" works as a looper pedal with one button. The states:

| State | LEDs | A tap | A double tap | Undo (A released after 1.2 s, no pad) |
| --- | --- | --- | --- | --- |
| Empty | dim white | record the first take | – | – |
| First take | all red, a click on each beat | close the loop, then play | close the loop, then stop | throw the take away: empty |
| Play | all green | overdub | stop | remove the last layer |
| Overdub | all red | play | stop (the overdub stays) | throw the overdub away: play |
| Stop | dim green | play from the start | – | remove the last layer (the last one: empty) |

- **A tap and a hold** (changed while building, see [Decision records](#decision-records)). A tap is a press shorter
  than 0.4 s. It acts at the press, as on a pedal: the loop closes, an overdub starts or ends on the beat you
  press. A press that turns into a hold (0.4 s) takes its action back, so a hold never changes the loop. Two
  exceptions: a stopped loop plays from its start at the release of the tap (a stopped loop has no beat to keep, and
  a hold to open a menu must not start it), and the click of a new first take sounds from the first beat after the
  release. The notes that you play between the press of the tap that ends an overdub and its release are not part
  of the overdub.
- **Double tap.** A second tap within 0.4 s of the first stops the loop. The first tap is not taken back: a closed
  first take stays closed, an empty overdub is thrown away.
- **Undo** (Frederik; the times of [looper PRD 0006](0006-calmer-long-press.md)). Hold "A": at 0.4 s
  the pads blink white once (setup is ready). Hold on without a pad: at 1.2 s all pads turn red. Release "A" after
  1.2 s: the last layer goes, with a short falling sound. Release before 1.2 s: nothing happens. A tap on a pad while "A" is held opens its setting, at any time: no undo
  then. Each new overdub is a layer, the first take too.
- **Clear** (Frederik, as on the TC Electronic Ditto). Double tap "A" and hold the second tap. The
  pads turn red at 1.2 s, as for undo. Release "A" after 1.2 s: the whole loop goes, all layers, back to empty.
  Release before 1.2 s: the loop stops, as after a double tap (Frederik). A tap on a pad while "A" is held opens its
  setting: no clear then. It works in every state with a loop.
- **A played pad** lights amber over the red or the green, as in our firmware. On each start of the loop, all
  pads flash brighter once, so you see where the loop starts (proposal).

### The first take

- The first tap on "A" starts the click: one tick on each beat, at the tempo of the tempo setting. The click plays
  only during the first take.
- The loop starts at the first note that you play, on the click at or before it. A note up to a 16th early counts
  for the next click. So you can wait as many clicks as you want, and start on any click.
- The tap on "A" that closes the loop is counted in whole beats: a tap up to a 16th after a beat counts as that
  beat, a later tap as the next beat.
- **3/4 or 4/4, 4/4 first** (Frederik). There is no meter setting, and the clicks are all the same. A
  take of exactly a whole number of 3/4 bars stays that length. Every other take grows to the next whole bar of
  4/4. Any number of bars, 1 to 16. So a take gets at most 3 beats longer. Examples: 6 beats stay 6 (2 bars of 3/4);
  9 stay 9 (3 bars of 3/4); 7 become 8 (2 bars of 4/4); 10 become 12 (3 bars of 4/4); 5 become 8.
- If the loop grows, you can play on until its end: the recording ends at the end of the loop, then it plays.
- No note played before the tap: nothing is recorded, back to empty.
- The longest loop: 16 bars (Frederik). 3/4 up to 48 beats; a longer take is 4/4. At 64 beats (16 bars of 4/4),
  the first take closes by itself.
- An overdub has the length of the loop. It never changes the length.

### Quantization

- Each note is recorded on the nearest 16th. Its length (bass, keys, lead: how long the finger stays on the pad)
  is recorded in 16ths too, at least one.
- You hear your note at once when you play it. The loop plays it on its 16th from the next pass on. A note that
  you recorded in this pass does not play a second time in this pass.
- The loop keeps notes as steps, not as time. A new tempo changes the speed of the loop.
- A note keeps its pitch as recorded (the root and the scale at the time). A new root or scale changes only the
  notes that you play next (Frederik). A chord keeps its notes too.

### Instruments

All of them use the 8-bit voices of `chip.c` (PRD 0026): a pulse, a 4-bit triangle and noise. The keys need a
new voice that rises and holds while the finger stays.

| Pad (A held) | Instrument | Voices | Sound | Octave of pad 4 (root D) |
| --- | --- | --- | --- | --- |
| 1 | drums | 1 per pad | noise and triangle hits | – |
| 2 | bass | mono | the triangle of the 8-bit bass | D2 |
| 3 | keys | poly, 12 voices | a soft 8-bit pad: a pulse with a slow pulse-width sweep, a rise of about 0.1 s, a fall of about 0.3 s | D3 |
| 4 | lead | mono | the pulse lead of 8-bit mode (50 % duty, as Frederik picked in PRD 0026), a little vibrato on a long note | D4 |

- **Mono:** a new note on bass or lead stops the note before it. A live note also stops a note of the same
  instrument that the loop plays.
- **Bass, keys and lead hold** while the finger is on the pad, then fade. Drums are hits.
- **Strength** sets the volume, as in our firmware.
- **Drums:** each pad is one sound, low to high in the zig-zag:

| Pad | 4 | 5 | 3 | 6 | 2 | 7 | 1 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Drum | kick | snare | closed hi-hat | open hi-hat | low tom | high tom | clap | crash |

### Keys: chords

- Pad k plays the triad of the scale on its note: the note, the third and the fifth of the scale. In D Ionian:
  pad 4 D major, pad 5 E minor, pad 3 F♯ minor, and so on. In harmonic minor, pad 4 is D minor, pad 5 E
  diminished, pad 3 F augmented, pad 2 A major.
- The chords stay near each other: the notes move by inversion into one octave and a half from D3 (first guess),
  so a change of chord does not jump.
- **Chromatic (scale 8):** keys play single notes, as the lead, poly. You build each chord with your fingers.

### Tilt

The tilt is the angle from gravity, as in PRD 0023 and PRD 0024. Toward you or away: past 25°; back below 20°.

- **Bass and lead:** tilt toward you: one octave up. Away from you: one octave down. As on scale 8 of our firmware
  (PRD 0023, test 2).
- **Keys:** 8 directions change the chord, after the default joystick of the HiChord. The chord takes the tilt at
  the strike; while you hold the pad, it follows the tilt at once
  ([looper PRD 0005](0005-chord-follows-the-tilt.md)). Flat: the triad of the scale.

| Tilt | HiChord | Major chord (C) | Minor chord (Dm) |
| --- | --- | --- | --- |
| away | up | minor (Cm) | major (D) |
| away and right | up-right | dominant 7th (C7) | dominant 7th (D7; the HiChord manual gives no minor example) |
| right | right | major 7th (Cmaj7) | minor 7th (Dm7) |
| toward and right | down-right | 9th (Cmaj9) | 9th (Dm9) |
| toward | down | sus4 (Csus4) | sus4 (Dsus4) |
| toward and left | down-left | 6th (C6) | sus2 (Dsus2) |
| left | left | diminished (Cdim) | diminished (Ddim) |
| away and left | up-left | augmented (Caug) | augmented (Daug) |

  A diminished chord of the scale (Bdim in C) gets minor with a tilt to the left, as on the HiChord.
- On chromatic keys the tilt changes the octave, as on the lead (proposal).
- The drums ignore the tilt.

### Setup (A held)

Hold "A" until the pads flash white (0.4 s), then tap a pad.

| Pad | Setting | How |
| --- | --- | --- |
| 1–4 | drums, bass, keys, lead | the tap picks it. No menu stays open |
| 5 | scale | opens the menu. Pad k picks scale k |
| 6 | root | as in our firmware: dial, one octave up with more taps, 3 octaves |
| 7 | tempo | as in our firmware: dial, tap tempo, 40–240 BPM, first 90 |
| 8 | – | nothing for now (Frederik) |

- While "A" is held, the pads show the state: the picked instrument bright in its color, the others dim; pad 5 in
  the color of the scale.
- A tap on "A" closes an open menu, as in our firmware. That tap does not change the loop.
- **Scales** (proposal: from bright to dark, the order Frederik wrote them in, Locrian left out):

| Pad | Scale | Steps |
| --- | --- | --- |
| 1 | Lydian | 1 2 3 ♯4 5 6 7 |
| 2 | Ionian (major), the first scale | 1 2 3 4 5 6 7 |
| 3 | Mixolydian | 1 2 3 4 5 6 ♭7 |
| 4 | Dorian | 1 2 ♭3 4 5 6 ♭7 |
| 5 | Aeolian (natural minor) | 1 2 ♭3 4 5 ♭6 ♭7 |
| 6 | Phrygian | 1 ♭2 ♭3 4 5 ♭6 ♭7 |
| 7 | Harmonic minor | 1 2 ♭3 4 5 ♭6 7 |
| 8 | Chromatic: the outer zone of a pad the major scale, the inner zone a semitone lower (PRD 0023) | all 12 |

### Memory

- A note is about 6 bytes: the step, the length, the instrument, the pitch (a chord: its notes), the strength, the
  layer. 16 bars have 256 16ths. 2,048 notes need 12 KB of DTCM (first guess). The loop has no audio, so the
  64 KB of DTCM are enough.
- Undo removes the notes of the last layer.

### The saved loop

Frederik wants to go on with a loop the next day.

- **Where:** flash sector 5 (128 KB at 0x08020000). The F730 is specified for 64 KB, but the die has the 512 KB
  map of the family. Sector 4 works on Frederik's Orba ([ADR 0011](../../handpan/adrs/0011-settings-in-flash-sector-4.md));
  sector 5 is not tested yet. The handpan settings are in sector 4, and the looper never writes it: they stay as
  they are.
- **Not the W25Q40:** it holds the stock RAM code and presets. We never write it.
- **What:** the notes (12 KB at most), the length, the layers, and the settings of the looper (instrument, scale,
  root, tempo, volume), with a version and a CRC.
- **When:** at power-off, at auto-off and at the low-battery cut, once the sound has faded. Only if the loop changed
  since the last save. A save erases the sector (a 128 KB erase: about 1–2 s, first guess, M0 measures it) and writes
  the loop. Flash lasts at least 10,000 erases: one save a day is 27 years.
- **At the start:** a valid loop comes back in the stop state (dim green): one tap on "A" plays it. A bad CRC or no
  loop: empty, with the default settings.
- **If sector 5 fails** in M0: the looper saves nothing, and every start is empty (Frederik: "that's fine").
- Restoring stock writes sectors 0–3 only. The saved loop stays; stock does not read it.

### A second firmware

As in experiment PRD 0007: `firmware/looper` copies `board`, `leds`, `audio`, `imu`, `capsense`, `touch`, `power`,
`daily`, `chip`, `chromatic`, `dial`, `controls` (the parts it needs) and `link.ld`. Images: `loop` (test, image
number 60) and `looper` (daily, 61, `looper.bin`, so its name never mixes up with `orba.bin`). The status block
stays the same, so `tools/read_status.py` reads both firmwares.

The maze also used `firmware/looper`, on its own branch. It is parked and not on main, so the looper takes the folder.
If the maze comes back, it gets `firmware-3/`.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | `make -C firmware/looper` builds `build/fw2/loop.bin` and `build/fw2/looper.bin`. Each fits the 64 KB of code flash. `make -C firmware/handpan` and its images do not change. |
| F2 | Both images keep the battery safe ([ADR 0005](../../handpan/adrs/0005-charger-off-unless-the-stock-rule-runs.md)). The daily image has the power button, auto-off, gauge, watchdog and crash restart of PRD 0004. A playing loop counts as use for auto-off (proposal). |
| F3 | The test image ends with Vol+ and Vol− held 2 s, into DFU. `tools/read_status.py` reads its status block and log. |
| F4 | "A" runs the states of [The loop](#the-loop): tap, double tap, hold for setup, release after 1.2 s for undo ([looper PRD 0006](0006-calmer-long-press.md)). A hold never changes the state. A pad tap during the hold never undoes. The LEDs show the state. |
| F5 | The first take: the click on each beat; the loop starts on the click of the first note; a whole number of 3/4 bars stays, every other take grows to the next whole bar of 4/4 (at most 3 beats more); 1 to 16 bars. |
| F6 | Every note is recorded on the nearest 16th, with its length in 16ths. It plays once per pass, never twice in the pass in which it was recorded. |
| F7 | Undo removes the last layer, the first take too. A double tap on "A" with the second tap held and released after 1.2 s clears the whole loop. A pad tap during the hold never clears. Pad 8 with "A" held does nothing. |
| F8 | 4 instruments: drums (8 sounds), bass (mono), keys (poly chords), lead (mono). A new note of a mono instrument stops the one before, also a note of the loop. |
| F9 | Keys play the triad of the scale on the pad's note. The 8 tilt directions change it as in [the table](#tilt), also while the pad is held ([looper PRD 0005](0005-chord-follows-the-tilt.md)). On scale 8 they play single notes. |
| F10 | On bass and lead, a tilt away or toward plays one octave higher or lower. |
| F11 | 8 scales, the root (12 semitones in 3 octaves, as in our firmware) and the tempo (40–240 BPM, dial and tap tempo) with "A" held, as in [Setup](#setup-a-held). |
| F12 | Host checks: `tools/test_looper.c` checks the states of "A" (recorded presses), the loop length rule, the quantization, undo and the chords. `tools/render_looper.c` renders the instruments and a short song as WAVs in `build/host/looper/`. |
| F13 | The audio load stays within 40 % ([ADR 0007](../../handpan/adrs/0007-audio-load-budget-40-percent.md)) with a full loop: 8 drums, bass, 4 chords, lead and a live note. |
| F14 | The looper writes flash sector 5 only, never sectors 0–4 and never the W25Q40. The handpan settings survive a round trip to the looper and back. |
| F15 | At power-off, auto-off and the low-battery cut, a changed loop and the looper settings are saved in sector 5 (version, CRC). At the next start a valid loop is back in the stop state; one tap on "A" plays it. A bad record starts empty. If M0 shows that sector 5 fails, F15 is dropped and every start is empty. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M0 | `probe_store` (test image 62): pattern passes over all of sector 5, then 18 saves of a full 16 KB slot (two erases), read back; power cycle; again. As `probe_settings` did for sector 4 in PRD 0025 M1 ([Test session](#test-session), test 0) | no flash error, the record survives the power cycle, the erase time well under the watchdog's 1.4 s. Then flash `build/fw/orba.bin` back |
| M1 | F4–F7, F9 and the save format of F15 as checks in `tools/test_looper.c` | they fail before the code exists. **Done:** 55 checks pass |
| M2 | The sounds of F8 rendered on the Mac: drums, bass, keys with all 8 tilt chords, lead, a song of 4 layers | Frederik likes them by ear. **Rendered:** 12 checks pass; waiting for Frederik's ear |
| M3 | F1–F14 in `firmware/looper`; architecture.md and hardware.md updated for two firmwares | the project's checks pass; the size. **Done:** `loop` 22.0 KB, `looper` 22.2 KB of 64 KB |
| M4 | Test 1: Frederik plays the user stories with `loop` | by hand, the log: the presses of "A", the undo holds, the tilt while keys play; `isr_max_cycles` at most 115,200. Then flash `build/fw/orba.bin` back |
| M5 | Test 2: `looper` in daily use, on battery: make a loop, turn off, turn on the next day | by hand; the loop is back. Then flash `build/fw/orba.bin` back. The way back is stock 0.15.13 ([hardware.md](../../hardware/hardware.md#development-loop)) |

## Options considered

- **The tap acts at the release, timed at the press** (the first proposal). For: a hold never changes the state.
  Against, found while building: the loop learns of the tap only at the release, about 100 ms after the press. A
  loop closed on beat 1 would play its first notes 100 ms late. **The tap acts at the press, and a hold takes it
  back** (built). For: the loop plays on the beat you press. Against: a hold to open a menu while the loop plays
  starts an overdub for 0.4 s (nothing is recorded unless you play), and a hold in the first take closes the loop for
  0.4 s.
- **The loop length** (Frederik chose the last one):
  - a meter setting before the first take, an accent on beat 1. Against: one more setting.
  - the next multiple of 3 or 4 beats. Against: a 4/4 loop closed one beat late becomes 9 beats (3/4).
  - 1, 2, 4, 8 or 16 bars only. Against: a take can grow a lot (5 bars become 8).
  - **whole bars, 4/4 first, 1 to 16 bars:** a whole number of 3/4 bars stays, the rest grows to the next 4/4 bar.
- **Notes** (Frederik chose pitches): as pitches, a new scale or root changes only what you play next. As pads
  (scale steps), a new scale would re-harmonize the whole loop. Root only: a new root would transpose the loop.
- **Undo** (Frederik chose the last one): at 0.8 s while held; at 1.2 s while held; **at the release after 0.8 s**.
  The release is safest: you can think about a menu pad as long as you want.
- **Pad 8:** nothing, clear the loop, mute the instrument, click volume. Frederik first chose clear, then nothing:
  the clear moved to "A", as on the TC Electronic Ditto.
- **Clear:** pad 8 held 1 s with "A" held; **a double tap on "A" with the second tap held** (Frederik chose it). The
  same gesture as undo, with a double tap first: one button for the whole loop.
- **The click** (Frederik chose the first take only): also in overdubs; only in overdubs without drums.
- **Where to save the loop:** flash sector 5 (chosen: untested flash can only lose the loop); sector 4 next to the
  handpan settings (against: its 64-byte slots, and a full sector erase would touch the handpan settings); the
  W25Q40 (never: it holds stock code).

## Risks

- **Sector 5 is untested.** M0 tests it first. If it fails, the looper saves nothing.
- **The erase and the watchdog.** The daily image runs the watchdog (about 1.4 s, it cannot be stopped). During an
  erase, flash reads stall, so nothing feeds it. M0 measured the 128 KB erase of sector 5: 862 ms, 540 ms under the
  watchdog. The daily image feeds the watchdog right before a save.
- **The save at the low-battery cut.** A save takes 54 ms, or 0.9 s when it must erase (every 8th save). The
  cut starts the save before it turns the power off.
- **Tilt while you play.** On keys, every strike reads the tilt. PRD 0023 found that the Orba tilts little while
  you play, but 8 directions are finer than 2. Test 1 logs the tilt at each strike.
- **The keys voice** is new: a pad sound with a rise and a hold. It needs an attack and a sustain in the copy of
  `chip.c`.
- **Late taps.** The loop closes on a tap. A tap more than a 16th late adds a bar in 4/4. Test 1 shows if the
  tolerance must grow to an 8th.

## Built

On branch `feat/exp-0013-looper`, not committed. M0 passed the same day ([test 0](#test-session)):
sector 5 keeps the loop. M1–M3 built the same day, while Frederik was away; he checks everything at once in
tests 1 and 2.

- `firmware/looper`: `Makefile` (output `build/fw2/`, one step with `-Os -flto`), copies of `board.c/h`, `leds.c/h` and
  `link.ld` (only its comment changed).
- `store.c`, `store.h`: the saved loop in sector 5 (SNB 5). 8 slots of 16 KB, append-only: a header (sequence
  number, size, CRC, magic `LOP1` written last) and up to 16,368 bytes. The newest valid slot loads; a save erases
  the sector only when all 8 slots are used. The flash code is a copy of `firmware/handpan/settings.c` with SNB 5.
- `probe_store.c` (image 62, 4,152 bytes of code, 32 KB of RAM for two records): loads the record and counts the
  boot; two pattern passes over all 32,768 words and three erases, each read back; then 18 saves of a full slot (a
  pattern from the boot count), which force two erases; the load must return the last record byte for byte.
  `tools/read_status.py` reads its status block as is (no log).
- `looper.c`, `looper.h` (M1, portable): the loop as notes on 16ths (8 bytes a note, 2,000 notes, 64 layers, in one
  block `struct looper_data` that `store.c` saves as it is) and the states of "A". The clock is a position in 16ths
  from an anchor time, so a new tempo keeps the place. `looper_tick` in the main loop: the hold at 400 ms (takes the
  press back), the auto close at 64 beats, the click, and the playback (the ends of notes before the starts, a note
  recorded ahead of the playback skips its start and its end in that pass). The length rule is `looper_beats`.
- `keys.c`, `keys.h` (M1, portable): the 7 modes and chromatic, the zig-zag, the chords (triad of the scale, the
  HiChord table, the notes folded into base .. base + 17), and the tilt: gravity low-passed with 100 ms, the octave
  of `chromatic_tilt`, the 8 directions past 25 degrees, flat below 20, a direction holds within 30 degrees of its
  middle. Right is -Y, a first guess (right-handed axes): test 1 logs it.
- `chip.c`, `chip.h`: the copy of PRD 0026, now with a rise, a hold step while the finger stays, a release, a
  triangle LFO for the lead's vibrato (0.6 % after 350 ms, 5.5 Hz) and the keys' pulse-width sweep (±15 %, 0.7 Hz).
- `voices.c`, `voices.h` (M2): 8 drum voices (kick and low tom from the 8-bit band, snare, hi-hats, clap and crash
  of noise, a high tom), bass (triangle, gain 0.40: A-weighted 3.8 dB under the lead), lead (50 % pulse, the glide
  of PRD 0016), 12 keys voices (the oldest is taken for a new note), the click (the band's wood block), undo (a fall
  from 880 to 220 Hz), clear (880 to 110 Hz). A queue of 64 commands from the main loop; the audio interrupt runs
  them at the start of each block. Levels: drums −37.7, bass −39.6, keys −38.4, lead −35.8 dB(A).
- `audio.c`: the copy, mixing only the voices and the limiter (`AUDIO_PARTS` 2). No USB audio, no room.
- `loop.c` (M3): the images `loop` (60) and `looper` (61, `DAILY`). Copies of `capsense`, `touch`, `dial`, `imu`,
  `power`, `daily`, `chromatic`, `modal`. "A" goes to the looper unless its tap closes a menu; a pad with "A" held
  past 400 ms is a menu tap (no undo then). The menus, the dial, tap tempo and the volume buttons follow
  `firmware/handpan/controls.c`; a new root plays a soft keys note. The tempo menu clicks while the loop is empty or
  stopped. Lights: empty dim white, first take red with a pulse on each click, overdub red, play green, stop dim
  green, a played pad amber, a flash on each loop start, the octave flash of PRD 0023 on bass and lead. With "A"
  held: a white flash at 400 ms, then the instruments (the picked one bright), pad 5 the scale color, 6 and 7 white;
  without a menu pad the pads fill with red until 800 ms. Save at power-off, auto-off and the low-battery cut (only
  when the loop or the settings changed); load at the start (the loop stopped). The log of `loop`
  (`build/device/log_60.csv`): strikes with the tilt, "A" down and up with the hold, the tilt every 250 ms.
- `tools/test_looper.c` (55 checks), `tools/render_looper.c` (WAVs in `build/host/looper/`: `drums`, `bass`,
  `keys`, `lead`, `click_undo_clear`, `song`; 12 checks), `tools/read_status.py` (log formats 60 and 61).

Not checked on the Orba: everything of M1–M3. The audio load is not measured (worst case: 25 voices at once).

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 0 | `probe_store` (image 62) | M0 | Vol+ at power-on (DFU), `dfu-util -a 0 -s 0x08000000:leave -D build/fw2/probe_store.bin`. The pads glow dim blue for about 15 s, then green (all checks passed) or red, for 4 s; then DFU. Run `python3 tools/read_status.py`. Then the power cycle: USB out, power off, wait 1 minute, USB in, press power (no Vol+): the probe runs again and must show 2 green LEDs. Run `read_status.py` again. Then flash `build/fw/orba.bin` back (your handpan settings in sector 4 stay) | run 1: `debug[7]` 1 (all checks), `debug[8]` 0 (erase and program errors), `debug[9]` 0 (bad words), `debug[10]` the 128 KB erase in µs (must be well under 1.4 s), `debug[14]` 2 (saves with an erase), `debug[5]` the slowest of them, `debug[11]` a save without an erase, `debug[3]` the first save, `debug[13]` a load, `debug[12]` 128 KB programmed word by word. Run 2: `debug[0]` 1 (the record survived the power cycle), `debug[1]` 2, again all checks passed. **Result:** run 1 green, all checks passed: no erase or program error, no bad word, the 128 KB erase 862 ms (860 ms in a save, 2 saves with an erase), a 16 KB save 54 ms (the first 53.5 ms), 128 KB programmed word by word 437 ms. Run 2 was not read (Frederik did not see its 4 s of lights, and `orba` overwrote the status), so sector 5 was read over DFU after `orba.bin` was flashed back (`build/device/sector5.bin`): slots 0 and 1 valid (sequence 17 and 18, CRC right), boot count 2, all 8,184 words of both records right, slots 2–7 erased. So run 2 loaded the record of run 1 after the power cycle and wrote its 18 saves; flashing `orba.bin` left sector 5 as it was. M0 passed |
| 1 | `loop` (image 60) | M2, M4, F4–F13 | First listen on the Mac: `build/host/looper/song.wav`, then `drums`, `bass`, `keys`, `lead`, `click_undo_clear`. Flash `build/fw2/loop.bin` (Vol+ at power-on). The pads light up along the zig-zag, then dim white (empty; the record of probe_store is not a loop). Play the user stories: hold "A" until the white flash, tap pad 1 (drums); tap "A" (red, clicks), start on a click, 2 bars, tap "A" on beat 1 (green). Hold "A", tap pad 2 (bass), tap "A", play a line with a tilt toward you and away, tap "A". Keys (pad 3): tap "A", play chords flat, then tilted in each of the 8 directions, tap "A". Undo: hold "A" until all pads are red, let go. Lead (pad 4). Double tap: stop; tap: play. Try the scale menu (pad 5), the root (pad 6) and the tempo (pad 7) while the loop plays. Clear: double tap, hold the second until red, let go. Make one more loop, then end with both volume buttons held 2 s (it saves the loop), read the status. Then flash `build/fw/orba.bin` back | Frederik: the sounds, the feel of "A" (the tap on the beat, the hold, undo, clear), the chords by tilt, the length rule. From the log (`log_60.csv`): kind 1 rows of the keys: `dir` against the direction played (if left and right are swapped, `right` changes its sign); kind 3 rows: the holds; `isr_max_cycles` at most 115,200 (F13), `debug[15]` 0 (no note lost), `debug[9]` 1 save, `debug[10]` 0 **Result (test 1a, a free jam instead of the steps):** 148 s, ended by the buttons. Frederik: "it works sooooo nice!". A loop of 2 bars (8 beats, closed on the beat) with 3 layers: drums, then bass and keys as overdubs; the lead played live on top, not recorded (a hold of 5.5 s took its overdub back). 38 notes, none lost (`debug[15]` 0). Audio: the slowest block 35,951 cycles, 31 % of the 40 % budget (F13 met); no audio error. One save of 2.2 ms, no error; the loop ended stopped and is in sector 5. Not tried: undo, clear, the tilt (every strike flat, no octave), so the axis of "right" is still a guess. The menus for the instruments were used (holds of 0.8–1.1 s with a pad: no undo, as planned). After a power cycle `loop` started with the saved loop (Frederik: "loop loaded when powering on again"): F15 works. Later the same day Frederik tried undo and the tilt: "undo and tilt also work perfectly". Clear is not reported yet |
| 2 | `looper` (image 61) | M5, F2, F15 | After test 1 and its changes: flash `build/fw2/looper.bin`. On battery: the loop of test 1 is back, dim green; tap "A": it plays. Make a song, turn off with the power button, turn on the next day: the song is back. Use the volume buttons, the charge gauge; leave it 10 minutes stopped (auto-off) | By hand: the user stories, the saved loop. Then flash `build/fw/orba.bin` back; the handpan settings are as before (F14). The way back is stock 0.15.13 ([hardware.md](../../hardware/hardware.md#development-loop)) |

## Decision records

Taken with Frederik:

- **A copy in `firmware/looper`, no shared code yet.** As for the maze: shared code only if the looper is a success.
- **The loop length: whole bars, 4/4 first, 1 to 16 bars.** A take of exactly a whole number of 3/4 bars stays;
  every other take grows to the next whole bar of 4/4. 16 bars are "plenty".
- **Notes keep their pitches.** A new scale or root changes only what you play next.
- **The loop starts on the click of the first note.** You wait as many clicks as you want.
- **Clear as on the TC Electronic Ditto:** double tap "A", hold the second tap, release after 0.8 s. Released
  before 0.8 s, the loop stops, as after a double tap. (1.2 s since [looper PRD 0006](0006-calmer-long-press.md).)
- **Pad 8 does nothing for now.**
- **The loop is saved at power-off**, to go on the next day. If that is not possible, it is fine.
- **The click plays in the first take only.**
- **Undo at the release after 0.8 s** (1.2 s since [looper PRD 0006](0006-calmer-long-press.md)). A pad tap during
  the hold opens its menu, and then there is no undo.

Proposed by Claude, for Frederik's review:

- **The tap acts at the press, and a hold takes it back** (changed from "acts at the release" while building): the
  loop plays on the beat you press. A stopped loop plays from the release; the click of a new take sounds from the
  first beat after the release.
- **The undo takes back the press first.** A hold that undoes in play mode first takes back the overdub its press
  started, then removes the layer before.
- **A playing loop counts as use for the auto-off** (F2): it plays on until you stop it or the battery is low.
- **The loop is saved only at power-off**, never while you play: a save stalls the flash reads for 54 ms (an erase
  0.9 s), and the sound would buzz.
- **Bass 3.8 dB(A) under the lead, the other instruments within 2.6 dB(A)**: A-weighting underrates a low bass, so
  it sits lower on paper.
- **The scales go from bright to dark**, Locrian left out, Ionian the first scale.
- **The HiChord default joystick table** for the 8 tilt directions on keys. The chord reads the tilt at the strike.
- **Chromatic keys:** the tilt changes the octave, as on the lead.
- **The drums low to high in the zig-zag:** kick on pad 4, crash on pad 8.
- **The loop in flash sector 5**, the handpan settings untouched in sector 4.
- **Images `loop` (60) and `looper` (61).**

## Open questions

None at the moment.

## Appendix: the concept (Frederik)

The original text, unchanged.

> Like with experiment 0007, I came up wuth an idea for a completely new orba firmware. We will build it in this
> repository in a new folder firmware/looper. For now, rather copy than making files reusable. We can do that later if
> the firmware turns out successful. Here is the idea:
> We build a looper firmware where A controls the loop. I write down everything I have in mind.
> 1) A long lights up quickly (as on our current firmware) to indicate you can select something.
> 2) A long + pads 1-4 select drums, bass, keys and a lead.
> 3) A long + 5 selects the scale. We will have normal classic scales (lydian, ionian, mixolydian, phrygian and so
> on. Definitely also Harmonic minor)
> 4) pads are ordered like on our current firmware. The scale plays on 4,5,3,6,2,7,1,8. A is no note.
> 5) A works like a tc electronic ditto looper. Hit once to go to recording state. All leds red. hit once more to
> stop recording and go to loop play state. all pads green. Hit again to cycle between record and play mode. double
> hit to stop playback. hit again and you are in play (because there was something recorded before). A hold long
> indicates you can enter a sub menu. Hold even longer (another 400ms?) undoes the last recording.
> 6) on bass and lead, you can tilt forward and backward to switch octaves while playing (like on lead of our
> current firmware)
> 7) A long + 6 selects the root (exactly as on our current firmware)
> 8) A long + 7 selects the bpm menu (exactly as on our current firmware.
> 9) while recording the first take, you always get a metronome click. You can then start anytime on a click.
> 10) Songs are either 3/4 or 4/4. Take this into account when stopping the loops and rather add a beat or two.
> 11) All recordings are quantized to 16ths.
> 12) Keys / chord: The keys play the chord of the note fitting the scale. Simple triad.
> 13) On keys, you can tilt orba in 8 directions to alter the chords (similar to a hichord. Check the hichord
> manual for what makes sense)
> 14) last scale (scale 8) is chromatic (like on our current lead instrument). Chromatic applies to bass and lead.
> chord plays single notes as well chromatic. You must construct your chords yourself.
> 15) bass and lead are mono. Chord is poly
> 16) drums: when drums is selected, each pad becomes 1 drum sound.
> 17) Pick sounds yourself. we can go with the chiptune sounds we already have in our firmware for bass, lead and
> drums. Chords play also some pads like sound that fits the style.

## Sources

- HiChord, the default joystick table: [HiChord manual](https://updater.hichord.shop/manual/) (firmware 1.8 and
  later; read).
