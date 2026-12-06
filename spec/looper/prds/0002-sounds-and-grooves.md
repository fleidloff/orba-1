# Looper PRD 0002: 8 sounds for bass, keys and lead, 8 grooves

- Status: done, checked by Frederik in daily use of `looper`. Built on `feat/looper-prd-0002-0003`, with looper PRD 0003; the WAVs by ear (M2) and
  test 1 (M4) waived; the sounds were reworked by [looper PRD 0009](0009-rework-the-instruments.md)
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md#setup-a-held): "A" + pad 1–4 picks the instrument **and opens its
  menu** (before: no menu stayed open). The saved loop gets a new version.
- Touches: `firmware/looper/voices.c/h` (the sounds), `chip.c/h` (new waves where needed), `loop.c` (the menus, the
  LEDs), `looper.c/h` (the sound of a note, the groove, the save format), new `grooves.c/h` (the 8 drum
  grooves), `tools/test_looper.c`, `tools/render_looper.c`, `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`.
  README and `docs/` only when the looper is released.

## Problem

Each instrument of the looper has one sound. A song of drums, bass, keys and lead always sounds alike. A groove must be
played in by hand before anything else, and that takes the most time in a short sketch.

## Goal

1. Bass, keys and lead each have 8 sounds. Pick one in the instrument's menu.
2. The drums have 8 grooves. Pick one in the drum menu, and the loop has a groove at once.
3. All 4 menus work the same: "A" + pad 1–4 opens the menu, pad k picks item k. A tap on "A" or 4 s without a touch
   closes it, as in our firmware.

## Users

| User | Wants |
| --- | --- |
| Frederik | songs that sound different from each other, and a quick start with a groove |

## User stories

1. The loop is empty. I hold "A" and tap pad 1: the drum menu opens. I tap pad 3: a groove plays at once, 2 bars long,
   and the loop plays (green). I tap "A": the menu closes.
2. I hold "A" and tap pad 3: the keys menu opens, pad 1 bright. I tap pad 2: I hear a short arpeggio. I wait 4 s:
   the menu closes. I tap "A" (overdub) and play chords: they play as fast 8-bit arpeggios.
3. I do not like the groove. I open the drum menu and tap pad 6: a new groove replaces the old one. I tap pad 6 again:
   no groove. I record my own drums, as before.
4. I record bass with sound 1, then overdub a second bass line with sound 4. Both play back, each in its own sound.

## Scope

### In scope

- 8 sounds each for bass, keys and lead ([Sounds](#sounds)).
- 8 grooves for the 8-bit kit ([Grooves](#grooves)).
- The same menu for pads 1–4; it closes with a tap on "A" or after 4 s.
- Each recorded note keeps its sound.

### Out of scope

- More drum kits (the hand drums of `firmware/handpan`): later, maybe.
- Swing: later, maybe.
- A second groove at a time, or own grooves saved as presets.
- Other sounds for drums played by hand: they stay the 8 sounds of PRD 0001.

## How it works

### The menus

| A held + pad | Opens | Pad k in the menu |
| --- | --- | --- |
| 1 | drums | groove k. A tap on the groove that plays turns it off |
| 2 | bass | sound k, a short note of it on the root |
| 3 | keys | sound k, a short chord of it on the root |
| 4 | lead | sound k, a short note of it on the root |

- Opening a menu also picks its instrument, as in PRD 0001. Opening a menu changes nothing else (not as PRD 0006 of
  `firmware/handpan`: the instrument has no sound to turn off).
- In the menu, the picked item is bright in the instrument's color, the others dim. With no groove, all 8 drum pads
  are dim.
- A tap on "A" closes the menu, and that tap does not change the loop (as in PRD 0001). 4 s without a touch also
  closes it. Pads 5–7 keep their menus.
- After the menu closes, the pads play the instrument with the picked sound.
- A recorded note keeps the sound it was played with. A new sound changes only what you play next (as the scale in
  PRD 0001).

### Sounds

All are small synth voices in the 8-bit style, no samples. Sound 1 is the sound of PRD 0001.

| Pad | Bass | Keys | Lead |
| --- | --- | --- | --- |
| 1 | triangle | soft PWM pad | 50 % pulse, a little vibrato |
| 2 | 25 % pulse | arpeggio: the chord as a fast arpeggio in 32nds of the loop tempo | 25 % pulse |
| 3 | sub: a square and the octave below | organ: a square and its octave | triangle flute |
| 4 | plucked string (Karplus-Strong) | strum: the notes 20 ms apart, plucked | glide: slides from the note before (80 ms) |
| 5 | FM, round and short | e-piano (2-operator FM) | echo: one repeat on the dotted 8th |
| 6 | slap: a pulse with a fast pitch drop | stab: short, staccato | strong vibrato |
| 7 | acid: a pulse-width sweep at each note | music box or bell | FM bell |
| 8 | octave: root and octave in turn, in 8ths | string pad: slow rise, two detuned pulses | 12.5 % pulse |

- Sounds that are too alike are boring (Frederik, PRD 0007 of `firmware/handpan`). If two sound alike in M2, one is
  replaced.
- All 8 sounds of an instrument have the same loudness by ear (rms within 2 dB as a first check, PRD 0019).

### Grooves

The 8-bit kit of PRD 0001 (kick, snare, hats, toms, clap, crash).

| Pad | Groove | Bars |
| --- | --- | --- |
| 1 | basic rock | 1 of 4/4 |
| 2 | four on the floor (house) | 1 of 4/4 |
| 3 | hip-hop, laid back | 2 of 4/4 |
| 4 | half-time | 2 of 4/4 |
| 5 | breakbeat | 2 of 4/4 |
| 6 | chiptune march, fast hats | 1 of 4/4 |
| 7 | shuffle (swung 8ths) | 1 of 4/4 |
| 8 | waltz | 1 of 3/4 |

- **A groove is the drum track of the loop, not a layer.** It plays next to the recorded layers. One groove at a
  time; a new groove replaces it; a tap on the groove that plays turns it off. Undo and the layers do not touch it.
  Clear turns it off too.
- **On an empty loop**, a groove sets the loop length (its bars) and the loop plays at once, on beat 1. You then
  overdub as usual. A loop that you record after it grows as in PRD 0001.
- **On a loop that plays**, the groove starts on the next beat 1 of the loop and repeats to fill the loop length. A
  groove of 2 bars in a loop of an odd number of bars ends after its first bar at the loop's end.
- **In the first take** (red, clicks), a groove plays at once in place of the click. The loop length is still set by
  the take.
- **No groove:** you record drums by hand, as in PRD 0001. You can also play drums by hand over a groove.
- **Strength:** the groove plays at a fixed volume, a little lower than a hard strike, with accents in the groove.
- **A fill:** on the last bar of the loop, each groove plays a small fill on the last count (a few 16ths of snare
  and toms, then the crash on the next beat 1). In a loop of 1 bar, the fill plays every 4th pass (proposal).
- **Undo** on a loop with a groove and no layers does nothing.
- The groove number is saved with the loop.

### The saved loop

- `inst` of a note holds the instrument (2 bits) and the sound (3 bits); the note stays 8 bytes.
- The saved block gets version 2 (`LOOPER_FORMAT`) and the groove number. A version 1 loop loads with sound 1 for
  every note and no groove; nothing is lost.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | "A" held + pad 1–4 picks the instrument and opens its menu. Pad k picks item k. A tap on "A" closes the menu without a change to the loop; so does 4 s without a touch. |
| F2 | Bass, keys and lead each have the 8 sounds of [Sounds](#sounds). A pad tap in the menu plays a short note or chord of the sound. |
| F3 | A recorded note plays back with the sound it was recorded with. |
| F4 | 8 grooves as in [Grooves](#grooves). One at a time; a tap on the playing one turns it off; undo does not change it (with no layers, undo does nothing); clear turns it off. A small fill plays on the last count of the loop. |
| F5 | On an empty loop a groove sets the length and plays at once; on a playing loop it starts on the next beat 1; in the first take it replaces the click. |
| F6 | The loop is saved with version 2 and the groove. A version 1 loop loads with sound 1 and no groove. |
| F7 | The audio load stays within 40 % (ADR 0007 of `firmware/handpan`) with a full loop, a groove and the heaviest sounds (FM, Karplus-Strong, 12 voices of the string pad). |
| F8 | Host checks: `test_looper.c` checks the menus (open, pick, close with "A" and after 4 s), the groove rules of F4–F5 and the load of a version 1 loop. `render_looper.c` renders the 24 sounds and the 8 grooves as WAVs and checks their loudness. |
| F9 | `looper.bin` and `loop.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F3–F6, F8 as failing host checks | they fail on the branch point |
| M2 | the 24 sounds and the 8 grooves as WAVs on the Mac | Frederik likes them by ear; sounds that are too alike are replaced |
| M3 | F1–F9 in `loop` | the host checks pass, `make -C firmware/looper` and `make -C firmware/handpan` |
| M4 | Test 1 on the Orba with `loop`: the user stories | Frederik, by hand; `isr_max_cycles` at most 115,200 in the log |

## Built

On branch `feat/looper-prd-0002-0003`, together with [looper PRD 0003](0003-eight-patterns.md), while
Frederik was away. He checks the WAVs (M2) and the Orba (M4) at once.

- `chip.c`, `chip.h`: new kinds `CHIP_DUAL` (two pulses at a pitch ratio: sub, organ, detuned strings), `CHIP_FM`
  (2-operator FM with a falling index, a parabola sine) and `CHIP_PLUCK` (Karplus-Strong on a string of 1,500
  `int16_t` that the owner gives, only the bass); `bend` (a slap starts an octave up), a start delay `wait` (strum,
  echo) and `chip_arp` (up to 4 pitches, a new strike on each step while the gate is on).
- `voices.c`, `voices.h`: 8 sounds each for bass, keys and lead, as in [Sounds](#sounds); `voices_on` takes the
  sound. The keys arpeggio is one voice for all held notes of sound 2, low to high, in 32nds; the octave bass is an
  arpeggio of root and octave in 8ths; the strum delays each note of a chord 20 ms; the glide lead starts at the
  pitch before (27 ms time constant, about 80 ms); the echo lead plays the line again 3 16ths later at 0.55 of the
  strength (a queue of 8 delayed notes). `voices_tempo` gives them the loop's tempo. Levels: the loudest 400 ms
  (A-weighted) of the same phrase, every sound within 0.2 dB of sound 1 of its instrument.
- `grooves.c`, `grooves.h` (new): the 8 grooves as one line a drum (`.` none, `o` ghost 48, `x` 82, `X` accent 108
  of 127), in ticks of a 24th of a beat, so the shuffle (8ths 4 ticks late, a triplet) and the hip-hop groove (every
  second 16th 2 ticks late) swing. Each groove has its own fill of 4 16ths.
- `looper.c`, `looper.h`: a note's `inst` is the instrument and its sound (`<< 2`); a loop event carries the sound.
  The groove is `groove` in the saved block (the spare word of version 1). It plays from its own tick clock `gtick`,
  which follows the playback: on an empty loop it sets the length and plays from beat 1; on a playing loop it waits
  for the next bar line; in the first take it plays in place of the click from the tap. The fill replaces the
  groove in the last beat of the loop (a loop of 1 bar: every 4th pass), and a crash follows on beat 1. Undo does
  nothing with only a groove; clear and the end of a loop turn it off. `LOOPER_FORMAT` is `LOO2`; a `LOOP` block
  (version 1) loads with sound 1 and no groove.
- `menu.c`, `menu.h` (new, portable): the setup menus of `loop.c` (open, pick, close with "A" or after 4 s), so
  `test_looper.c` checks them. The root and the tempo stay in `loop.c` (the dial).
- `loop.c`: "A" + pad 1–4 opens the instrument's menu; pad k picks groove k or sound k, with a short note (keys: the
  chord) of the sound on the root, 300 ms. Lights: the picked item bright in the instrument's color, the others dim.
  The picked sounds are saved in the settings (their spare bytes). The pick flash of PRD 0001 is gone: the menu
  shows the pick.
- `tools/test_looper.c` (93 checks, 38 new), `tools/render_looper.c` (WAVs `bass_1`..`8`, `keys_1`..`8`,
  `lead_1`..`8`, `keys_tilts`, `groove_1`..`8`; checks: each sound starts and ends, the 8 sounds of an instrument
  within 2 dB, the grooves within 6 dB).

Not checked: everything by ear (M2) and on the Orba (M4), the audio load (F7).

### Test checklist (image `loop`, with PRD 0003)

1. On the Mac: listen to `build/host/looper/bass_1`..`8`, `keys_1`..`8`, `lead_1`..`8` and `groove_1`..`8`. Tell me
   which sounds are too alike or not nice.
2. Empty loop: "A" + pad 1, tap pad 3: the hip-hop groove plays at once (green). Tap "A": the menu closes.
3. "A" + pad 3, tap pad 2: a short arpeggio. Wait 4 s: the menu closes. Tap "A" and play chords.
4. Record bass with sound 1, then overdub bass with sound 4: both keep their sound.
5. Drum menu, tap pad 6: the march starts on the next bar. Tap pad 6 again: off.
6. Listen for the fill and the crash at the end of the loop.

## Decision records

Taken with Frederik:

- **8 grooves, one kit.** Every pad does the same in every menu, so the UX is clean. The 8-bit kit only, for
  now.
- **Free recording stays.** Without a groove, drums are recorded by hand as in PRD 0001.
- **Menus close as in `firmware/handpan`:** a tap on "A" or 4 s without a touch.
- **Undo with only a groove does nothing** (Frederik).
- **A small fill at the end of the loop** (Frederik).

Proposals in this draft, for Frederik's review:

- **A groove is a drum track, not a layer:** so it can be swapped and turned off at any time, and undo stays for
  what you played. The other option: a groove is a layer (undo takes it back), but then a new groove would stack on
  the old one.
- **Pad 8 is a waltz in 3/4,** so a 3/4 loop is one tap away.

Side changes, kept by Frederik:

- **The picked sounds are saved** with the settings, so the menus show them after a power cycle.
- **The pick flash of PRD 0001 is gone:** the open menu shows the pick.

Taken by Claude while building, for Frederik's review:

- **A groove on an empty loop is the loop:** its length, playing; a tap on "A" then overdubs, and the length stays.
  For a longer loop, record a first take first and pick the groove in it.
- **A new groove on a playing loop starts on the next bar line**, not only at the loop's start: you hear it sooner.
  Turning a groove off acts at once.
- **In the first take with a groove, the loop starts where the groove starts** (at or before the first note), so
  the groove goes on without a jump. Without a groove it is the click before the note, as in PRD 0001.
- **The crash comes only after a fill.**
- **The loudness check:** the loudest 400 ms (A-weighted) of the same phrase, so a short stab and a long pad compare
  as by ear. The grooves differ by up to 5 dB by their density (the waltz is the quietest); the check allows 6 dB.


## Open questions

None.
