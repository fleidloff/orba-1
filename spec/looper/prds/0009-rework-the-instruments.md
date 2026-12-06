# Looper PRD 0009: rework the instruments of both worlds

- Status: done, checked by Frederik by ear on the Mac (3 rounds on the listening page), on
  `feat/looper-prd-0009-instruments`. The test on the Orba (M4–M6) was waived by Frederik: a problem on the Orba gets
  a follow-up PRD
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) (the 8-bit drum kit, the click of a first take), [looper PRD 0002](0002-sounds-and-grooves.md)
  (the 24 8-bit sounds), [looper PRD 0004](0004-coin-and-jump.md) (the coin and the jump, if kept in scope),
  [looper PRD 0006](0006-calmer-long-press.md) and [looper PRD 0008](0008-clear-an-instrument.md) (the sounds of a
  clear of an instrument and of a full clear), [looper PRD 0007](0007-lofi-mode.md) (the lofi kit, the 24 lofi
  sounds, the chimes on a side knock)
- Touches: `firmware/looper/voices.c/h` (the sounds and kits), `firmware/looper/chip.c/h` (voice parts that a new sound
  needs), `firmware/looper/loop.c` (the load test list), `tools/render_looper.c` (an audition set, the checks of the
  levels), `tools/test_looper.c` (only if a slot changes its behaviour), new `tools/audition.py` and
  `tools/audition.html` (the listening page), new `spec/looper/prds/0009-feedback.json` (Frederik's feedback),
  `spec/looper/docs/architecture.md`,
  `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

The instruments of both worlds were made fast, in one day each. Nobody tuned them by ear on the Orba.

1. **The 8-bit sounds were never checked by ear.** M2 of looper PRD 0002 (the WAVs) still waits.
2. **The lofi sounds had one short listen.** Test 1 of looper PRD 0007 used mostly keys 7, bass and drums. Two
   changes came from it (no crackle, a darker snare). The darker snare is not heard on the Orba yet.
3. **The selection was a first guess.** Some slots are close to each other on paper:
   - 8-bit lead: three pulse widths (50 %, 25 %, 12.5 %) and a pulse with strong vibrato.
   - Lofi lead: kalimba, handpan and music box (all struck tines or metal).
   - Lofi keys: felt piano, vibraphone and nylon strum (all resonators struck by a mallet).

   Sounds that are too alike are boring (PRD 0007 of `firmware/handpan`: Frederik wants clearly different instruments).
4. **Some slots are a way of playing, not a timbre:** the 8-bit keys arpeggio and strum, the octave bass, the echo
   and glide leads, the lofi nylon strum. They take a slot that a timbre could have.
5. **The load is tight.** FM costs about 10,500 cycles a voice a block, a pulse or a resonator about 5,000 (test 2
   and 3 of looper PRD 0007). The 8-bit FM keys with 12 voices take up to 114,836 of 115,200 cycles alone. The
   lofi keys have only 8 voices for this reason. Play in pattern 5 peaked at 98,298 (85 %).
6. **The sounds were matched in level on the Mac** (the loudest 400 ms, A-weighted), not by ear on the Orba's
   speaker or in headphones.
7. **The confirmation sounds of a delete are old and alike.** A clear of an instrument (looper PRD 0008) uses the
   undo sound of looper PRD 0001: a pulse that falls from 880 to 220 Hz in 60 ms. A full clear of the pattern: a
   25 % pulse that falls from 880 to 110 Hz in 120 ms. Both are 8-bit sounds, also in lofi patterns.
8. **The chimes on a side knock in lofi patterns may not fit.** Frederik wants other options, for example a crackle.
   Note: the crackle of the lofi texture went in test 1 of looper PRD 0007 ("too much, not needed at all"). That was
   a bed under the whole mix; a crackle on a knock is a short burst.

## Goal

1. Each instrument of each world has a selection of 8 sounds (8 drums for a kit) that Frederik picked: clearly
   different from each other, and each useful in a song.
2. Each sound is tuned by ear: its attack, decay, tone, strength response, range and level, on the Orba, on the
   speaker and in headphones.
3. The load stays in the budget, and the looper works the same as before.

## Users

| User | Wants |
| --- | --- |
| Frederik | 8 good sounds per instrument in each world, none a filler, all at the same loudness by ear |

## User stories

1. I open the bass menu in an 8-bit pattern and tap pads 1–8. Each sound is different, and I know at once which one
   fits my song.
2. I play the same keys part with each of the 8 lofi keys sounds. None sounds thin, harsh or too quiet next to the
   drums.
3. I play a soft strike and a hard strike on a lead pad. I hear the difference in loudness and in tone.
4. I switch from pattern 2 (8-bit) to pattern 6 (lofi). The volume does not jump.
5. I play the lowest and the highest note of the bass with the tilt. Both sound good, also on the speaker.

## Scope

### In scope

Two phases, in this order, one instrument at a time:

1. **Selection:** which 8 sounds each instrument has in each world. Keep, replace, drop, or move to another slot.
2. **Sound:** how each kept or new sound sounds, tuned by ear.

The instruments, in both worlds (8-bit and lofi):

- Drums: the kit of 8 drums played by hand (and so the sound of the grooves).
- Bass: 8 sounds.
- Keys: 8 sounds.
- Lead: 8 sounds.

Also:

- **New confirmation sounds** for a clear of an instrument and for a full clear of the pattern. Each clearly says
  "gone", and the two are easy to tell apart. With them, a new click for the first take.
- **The side knock in lofi patterns:** other options than the chimes, for example a short burst of crackle.

### Out of scope

- The grooves (their patterns, swing and fills). Their notes stay. Only where a replaced drum no longer fits a
  groove's line, that line changes (decision, question 3).
- The other knock sounds: the coin, the jump and the tape dip stay as they are (decision, question 4).
- The texture of the lofi world (wobble, low-pass): it stays as it is (decision, question 5). The lofi WAVs play
  with it on.
- A third world, more than 8 sounds per instrument, samples.
- The menus, the save format, the gestures, the keys voicing and the chords.
- `firmware/handpan`: it does not change. A fix in a copied module goes in both folders or is noted here (rule of
  `firmware/looper/CLAUDE.md`).

## How we work

### The listening page

A local web page on the Mac to listen to all samples and give feedback in rounds.

- **Start:** `python3 tools/audition.py` serves `tools/audition.html` and the WAVs of
  `build/host/looper/audition/` on `http://127.0.0.1:8009`. Python's standard library only, bound to the Mac
  (127.0.0.1), not the network.
- **The page:** one section per instrument and world (plus the confirmation sounds and the lofi side knock). Each
  sample has a play button, the buttons keep, replace and drop, and a text field for feedback. Where a sound has a
  before and an after, both play side by side.
- **Proposals:** each section has a text field for new sounds Frederik wants. Claude renders them as candidates in
  the next round.
- **The result:** each change is saved at once to `spec/looper/prds/0009-feedback.json` (no save button, so no feedback
  is lost). Each entry has the round, the sample, its WAV's round, the choice, the text and the time. Earlier rounds
  stay in the file.
- **A round:** Claude renders the WAVs and sets the round number. Frederik listens and writes. Claude reads the
  JSON, builds what is clear, asks about what is not, and renders the next round.
- The page is the first filter on the Mac. The final check is on the Orba (F2).

### Phase 1: the selection

For each instrument and world, in this order: keys, lead, bass, drums (each in both worlds), then the
confirmation sounds and the lofi side knock:

1. `render_looper.c` renders an audition set: the 8 current sounds in the same phrase, at the same level, in one
   WAV each and in one WAV in a row (bass and lead: a line over the tilt range; keys: a chord change; drums: each
   drum soft and hard, then groove 1).
2. Frederik listens on the page and gives per slot: keep, replace, drop, or a better place.
3. For each free slot and each proposal, Claude renders 2 or 3 candidates (with their load). Frederik picks on the
   page.
4. The selection goes into [The selection](#the-selection) as a table, with the reason for each change.

A slot that is a way of playing (arpeggio, strum, echo, glide, octave) is judged as any sound: kept if it is
useful in a song, replaced if not (decision, question 6).

The confirmation sounds and the lofi side knock go through the same steps:

- **Confirmation sounds:** the two current sounds, then 2 or 3 candidate pairs (clear of an instrument, full clear).
  One pair for both worlds (decision, question 10). The click of a first take is picked in the same round, one for
  both worlds (decision, question 11).
- **Lofi side knock:** the chimes, a short burst of crackle (Frederik's idea, one of many), and 2 or 3 more
  candidates from Claude, pitched and unpitched. Frederik picks by ear; the pitch rule follows from the pick. Each by strength (soft and hard knock), and in a lofi groove, since the knock is recorded into the loop.

### Phase 2: the sound

For each sound of the selection:

1. Frederik names on the page what is wrong (for example "too sharp", "too short", "the low notes boom").
2. Claude changes the parameters and renders the before and the after for the next round.
3. When the WAV is good, the sound goes on the Orba with `loop`. The speaker and the headphones are the final check.
4. Last, the levels: all 8 of an instrument by ear on the Orba, then both worlds against each other.

### The selection

Final after round 3 (Frederik: "I think we got it"). Frederik's words in quotes; all notes are in
`0009-feedback.json`. **Bold**: changed in this PRD.

#### Keys

| Slot | 8-bit | Lofi |
| --- | --- | --- |
| 1 | soft PWM pad | **Rhodes**: rounder, longer, a slow, deep tremolo (round 1: "very similar" to the Wurli) |
| 2 | arpeggio | **Wurli**: a bright bark, short, a fast, shallow tremolo |
| 3 | organ | felt piano |
| 4 | strum | **celesta** (the warm pad went: "does not fit the lofi vibe") |
| 5 | **e-piano**: a 12.5 % pulse ("more 8-bitty") | vibraphone |
| 6 | **chip piano** (the stab went: "too short") | **soft organ**: a near-sine FM organ ("even softer") |
| 7 | music box | nylon strum |
| 8 | string pad | **harmonium** (the string pad went: "same as the warm pad") |

Dropped candidates: harpsichord, chip brass, clavinet.

#### Lead

| Slot | 8-bit | Lofi |
| --- | --- | --- |
| 1 | 50 % pulse | **soft flute**: brighter ("less soft and more high end") |
| 2 | 25 % pulse | **muted trumpet**: less muted, less vibrato |
| 3 | triangle flute | whistle |
| 4 | glide | **Rhodes lead** (Frederik's proposal; the kalimba went) |
| 5 | echo | **handpan**: an inharmonic partial ("more metallic") |
| 6 | strong vibrato | nylon pluck |
| 7 | FM bell | **soft synth**: no glide |
| 8 | 12.5 % pulse | music box |

Dropped candidate: the saxophone.

#### Bass

| Slot | 8-bit | Lofi |
| --- | --- | --- |
| 1 | **triangle** through a 500 Hz low-pass ("sounds almost like a lead") | **picked electric** (the upright went) |
| 2 | 25 % pulse | electric, fingered |
| 3 | **picked chip bass** (the sub went: "not for the Orba speaker") | **plucky synth**, darker and 1.3 dB lower ("too present probably"; the sub went) |
| 4 | **clean pulse**, Frederik's proposal (the plucked string went: "not a bass") | **808**: an octave up, no glide ("too low") |
| 5 | FM | **Rhodes bass** (the muted pick went) |
| 6 | slap | **warm synth**: darker |
| 7 | acid | fretless with glide |
| 8 | octave | tape |

Dropped candidates: saw-like, growl, OC-2 octave bass, the octave-down versions, round triangle, muted synth.

#### Drums

| Pad | 8-bit | Lofi |
| --- | --- | --- |
| 1–3 | kick, snare, closed hi-hat | kick, snare, closed hi-hat |
| 4 | open hi-hat | **open hi-hat** (new; was the shaker) |
| 5–6 | low tom, high tom | low conga, rimshot |
| 7 | **clap** as 3 noise bursts 9 ms apart ("more like a clap") | **shaker** (moved from pad 4; the finger snap went) |
| 8 | crash | ride |

#### Looper sounds and the side knock

| Sound | Now |
| --- | --- |
| click of a first take | **a wood block** ("perfect") |
| clear of an instrument | **a soft wooden thud** |
| full clear of the pattern | **two thuds**, 140 ms apart ("maybe just 2x the soft wooden thud") |
| lofi side knock | **a wood rattle**: 3 to 6 wood clicks at uneven times, more and louder on a harder knock. No pitch, so the scale and root rule of the chimes goes (question 12) |

Dropped candidates: the low wooden tick, the falling tone, the swoosh, the long fall, the slower chimes, the crackle.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Each instrument of each world has 8 sounds (a kit: 8 drums) from [The selection](#the-selection), picked by Frederik. |
| F2 | Each sound passes Frederik's check by ear on the Orba, on the speaker and in headphones. |
| F3 | The 8 sounds of an instrument have the same loudness by ear. The Mac check stays as a first guard: within 2 dB of sound 1 of the instrument (the loudest 400 ms, A-weighted). The two worlds within 2 dB of each other. |
| F4 | In lofi patterns, a soft strike is quieter and softer in tone than a hard strike, in every sound where a real instrument does it, with cheap parameters only (the mallet, the FM index; no new low-pass per voice). 8-bit sounds change only their loudness. |
| F5 | Every sound sounds good over the whole range the Orba plays it in (all roots, the tilt, the octaves), on the speaker and in headphones. No deep sub bass that the speaker cannot play. |
| F6 | The audio load: `isr_max_cycles` at most 115,200 in play in each world. The load test of `loop` covers every new sound. A sound that costs more than the one it replaces says so in [The selection](#the-selection). |
| F7 | A slot keeps its number. A recorded note plays with the new sound of its slot (no new save format; the looper is still in test). |
| F8 | `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |
| F9 | Host checks: `render_looper.c` renders the audition sets and every sound as WAVs; each sound starts and ends; the levels of F3. `test_looper.c` still passes. |
| F10 | A clear of an instrument and a full clear of the pattern each play a new confirmation sound from [The selection](#the-selection), and a first take plays a new click; one set for both worlds. The two clears are easy to tell apart, and all three are heard over a playing loop on the speaker. |
| F11 | In lofi patterns, a side knock plays the sound from [The selection](#the-selection) (the chimes or a replacement, for example a crackle), by strength, recorded into the loop as drum 8 (looper PRD 0004). |
| F12 | The listening page of [The listening page](#the-listening-page): all samples of a round, keep / replace / drop and a text field per sample, a proposals field per section, before and after side by side; each change saved at once to `spec/looper/prds/0009-feedback.json` with its round; served on 127.0.0.1 only, standard library only. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | the listening page (F12) and the audition sets of all instruments in both worlds | Frederik opens the page, plays a sample, and his feedback is in the JSON |
| M2 | phase 1: the selection, instrument by instrument | Frederik picks; [The selection](#the-selection) is filled |
| M3 | the new sounds of the selection in `loop` | the host checks pass, `make -C firmware/looper`, `make -C firmware/handpan` unchanged |
| M4 | phase 2: the sound, instrument by instrument, WAVs then the Orba | Frederik, by ear |
| M5 | the load of F6 on the Orba | the status block and the load test (log kind 8) |
| M6 | test on the Orba with `loop`: the user stories, in both worlds | Frederik, by hand |

## Built

### M1

On branch `feat/looper-prd-0009-instruments`, branched from `main`.

- `tools/render_looper.c`: the audition set of a round in `build/host/looper/audition/round-N/` (argument: N, default
  1) and its `manifest.json`. 70 samples: keys, lead, bass and drums in both worlds, the looper sounds (the click and
  the two clears), the lofi side knock (the chimes). Keys, lead and bass: the phrase of looper PRD 0002, then a soft
  (0.3) and a hard (1.0) strike on the root, then the lowest and the highest note the Orba plays (bass D0 and D6,
  keys root D2 and D5, lead D2 and C8). Drums: each drum soft and hard; groove 1 for 4 bars as context. The clears:
  over 8-bit groove 1 on bar 2, then alone. The side knock: in lofi groove 1, then soft and hard alone. A row per
  instrument and world: the first 2.4 s of each sound, one after another. The old checks and WAVs are unchanged.
- `tools/audition.py`: the server (standard library only, 127.0.0.1:8009). It serves the page, the WAVs (with byte
  ranges, as Safari needs them) and the state; it checks each change against the round's manifest (the round, the
  sample or section, the choice, at most 4,000 characters) and writes `spec/looper/prds/0009-feedback.json` atomically.
  Only the Host `127.0.0.1:8009` or `localhost:8009` and only `application/json` posts, so another site in the
  browser cannot read or write the feedback.
- `tools/audition.html`: the page as in [The listening page](#the-listening-page). Also: a nav with the count of
  choices per section, a filter "only sounds without a choice", one sound plays at a time, the feedback of earlier
  rounds under each sample, a retry every 3 s when a save fails, a warning before the page closes with a change not
  saved. Light and dark, a phone layout, the keyboard and a screen reader (labels, a fieldset per choice).
- A later round of only changed sounds: Claude takes the unchanged samples out of its manifest, so "before" and
  "after" show only where a sound changed.

Checked: the host checks pass; `make -C firmware/looper`; `make -C firmware/handpan` unchanged. In the browser: a
choice, a note and a proposal saved at once and back after a reload; a WAV plays (18.1 s); a second one stops the
first; no sideways scroll at 375 px. A bad host, a text post and an unknown sample are refused. The test feedback is
deleted.

### Round 1: how to listen

```bash
python3 tools/audition.py
```

Open http://127.0.0.1:8009, keys first (8-bit, then lofi). Per sound: keep, replace or drop, and a note. New ideas
go in the proposals field of a section.

### Round 2

From round 1 and its answers ([The selection](#the-selection)). `python3 tools/audition.py`, round 2: 41 samples,
only what changed, before and after.

- **Tuned in `voices.c`** (they are the sounds now):
  - Keys 8-bit 5: a 12.5 % pulse with a slow pulse-width wobble, in place of FM (also cheaper).
  - Lofi Rhodes: rounder and longer (index 0.22 falling over 600 ms), a deeper, slower tremolo. Lofi Wurli: a
    brighter bark (index 0.5 over 70 ms, low-pass 3.5 kHz), shorter, a fast, shallow tremolo.
  - Lofi soft organ: a near-sine FM organ (an octave partial, index 0.07), low-pass 1.8 kHz, in place of two pulses.
  - Lofi flute: low-pass 5 kHz (was 2.5), more breath. Trumpet: low-pass 3 kHz (was 1.6), index 0.5, a quarter of
    the vibrato. Handpan: a third partial at 5.18 (inharmonic: metal), a harder mallet. Soft synth: no glide.
  - Bass 8-bit 1: the triangle through a 500 Hz low-pass. Lofi upright: low-pass 450 Hz (was 700), a shorter
    string. Lofi 808: an octave up, no glide. Muted pick: low-pass 700 Hz (was 1,400). Warm synth: 380 Hz (was 500).
  - Lofi kit: the open hi-hat on pad 4 (new), the shaker on pad 7, no finger snap; `grooves.c` plays the shaker on
    its new pad (chillhop and bossa sound the same).
  - Levels: all within 0.4 dB of sound 1 of their instrument again (the check of `render_looper.c`).
- **"Too high" and "lower" (bass lofi 1, 5, 6)** can mean the pitch or the tone. The tuned sounds are darker at the
  same pitch; an octave-down version of each is a candidate. The octave down reaches D-1 at the lowest root and
  tilt.
- **Candidates** (`render_looper.c`, through `voices_audition`, at the loudness of today's sound): keys 8-bit 6
  (chip piano, harpsichord, chip brass), keys lofi 4 and 8 (clavinet, celesta, harmonium), lofi lead (saxophone,
  Rhodes lead: Frederik names their slot), bass 8-bit 3 and 4 (saw-like, growl, picked), bass lofi 3 (OC-2 octave
  bass: its octave below is deep on the speaker; picked electric; plucky synth), the 8-bit clap as 3 bursts, the
  click (wood block, low wooden tick), the clear of an instrument (soft falling tone, wooden thud), the full clear
  (falling swoosh, long soft fall), the lofi side knock (slower chimes, a crackle burst, a wood rattle; host-only
  code in `voices.c` until one is picked).
- `render_looper` makes an audition round only with its round as the argument, and never writes over a round: its
  WAVs are the "before" of later rounds. It must be built with `-DVOICES_AUDITION`.

Checked: the host checks pass; `make -C firmware/looper` (`loop.bin` 48,272 bytes, `looper.bin` 47,612 of
64 KB); `make -C firmware/handpan` unchanged; no WAV of round 2 above 0.9. Not checked: by ear, the Orba, the load (the lofi
organ is FM now: as costly as the Rhodes; the 8-bit e-piano is a pulse now: cheaper).

### Round 3

From round 2 and three answers: the Rhodes lead takes the kalimba's slot; the chip brass goes; lofi bass slot 5 gets
new candidates. `python3 tools/audition.py`, round 3: 17 samples.

- **The picks are the sounds now** (`voices.c`), at the level of sound 1 of their instrument: see
  [The selection](#the-selection). The lofi bass order is Claude's: the picked electric on 1, the plucky synth on 3.
  The 8-bit bass slot 4 is Frederik's clean pulse (a 50 % pulse that holds), heard first in round 3.
- **The clap**: 3 noise bursts on the rattle's voices (free in the 8-bit world). **The looper's sounds** in wood: the
  click a wood block, the clear of an instrument a thud, the full clear two thuds. **The lofi side knock**: the wood
  rattle on its 6 voices.
- **Gone with the picks:** the chimes and their notes (`voices_chimes`, `chime_notes` in `loop.c`), the plucked
  string (`CHIP_PLUCK` in `chip.c`, its 3 KB buffer), the pulse sounds of undo and clear, the host-only styles. The
  glide of the 808 and the soft synth.
- `render_looper.c`: the side knock check is now the rattle (a soft knock quieter, it ends); the dip and the wobble
  are measured on a sine probe in place of bass 3. A candidate is matched by the phrase, as the level checks measure
  it (round 2 matched the whole sample: the picked electric was 11 dB too quiet by the check).

Checked: the host checks pass, all sounds of an instrument within 0.4 dB; `make -C firmware/looper`
(`loop.bin` 47,444 bytes, `looper.bin` 46,860; RAM 3.5 KB less); `make -C firmware/handpan` unchanged; no WAV of round 3
above 0.9. Not checked: by ear, the Orba, the load (the lofi organ, the picked electric and the Rhodes bass and lead
are FM).

### Round 4 and the end of phase 1

Round 3: all picks kept; the Rhodes bass takes lofi bass slot 5; the plucky synth "too present probably", kept to fill
its slot. The picked chip bass was marked "drop" with no note; Frederik: keep it. The selection is final.

- The plucky synth: low-pass 450 Hz (was 700); it is now 1.3 dB under the other lofi basses by the Mac check, inside
  the 2 dB guard. Round 4 has only this sound.
- `render_looper.c`: the candidate code is gone (`cands`, the matcher, the octave shift); `voices_audition` stays
  for the probe of the dip check and for a later round.

Checked: the host checks pass; `make -C firmware/looper` (`loop.bin` 47,444 bytes, `looper.bin` 46,860);
`make -C firmware/handpan` unchanged.

### Closed without the Orba test

Frederik: no time for a full test; build `looper.bin`, close the PRD, a follow-up when a problem shows. `looper.bin`
46,928 bytes (SHA-256 starts `755d81f2c5b8566a`). Open, not checked:

- **F2 and F5 on the Orba** (speaker and headphones), F3 by ear on the Orba.
- **F6, the load.** The costliest case is the same kind as before: 8 FM voices of lofi keys (the organ is FM now, as
  the Rhodes and the Wurli; play in test 4 of looper PRD 0007: 98,298 of 115,200 cycles). New: the wood rattle is 6
  resonator voices for about 100 ms on a side knock, costlier than the 6 sines of the chimes. The 8-bit e-piano is
  cheaper (a pulse in place of FM). If the sound crackles on a side knock over busy lofi keys, that is the first
  suspect.

The checklist below stays for a later test.

### Test checklist on the Orba (M4–M6, image `loop`)

1. Flash `build/fw2/loop.bin` (Vol+ at power-on), power on, wait 5 s: the load test runs at the start.
2. Pattern 1 (8-bit): each sound of keys, lead and bass from its menu; the drums by hand (the clap on pad 7). On the
   speaker, then in headphones.
3. Pattern 5 (lofi): the same; the open hi-hat on pad 4, the shaker on pad 7; a side knock (the rattle).
4. Record a loop; clear an instrument (the thud); a full clear (two thuds); the click of a first take.
5. Pattern 5, 1–2 minutes: keys sound 1 or 6 (Rhodes, organ) in chords over a groove, bass 1 or 5, lead 4.
6. Both volume buttons 2 s, then `python3 tools/read_status.py` before any other image. Tell me which sounds are off
   on the Orba.

## Decision records

Taken with Frederik:

- **One PRD for both worlds and all instruments.** The two worlds share slots, so a change in one is a question for
  the other.
- **Selection first, then the sound.** A sound is not tuned before it is sure to stay.
- **The details come in questions while we work,** not before the draft.
- **The order (question 1):** looper PRD 0007 and 0008 are done, so this PRD is the only open one. The darker lofi
  snare of PRD 0007, not heard on the Orba yet, is checked here with the lofi kit.
- **The order of the instruments (question 2): keys, lead, bass, drums.** The keys have the most voices, the most
  load and the most alike sounds, so their result limits what the others can cost. The drums come last, so the kit
  is tuned against the finished sounds.
- **A replaced drum: fix only what breaks (question 3).** The grooves keep their notes. Where a new drum no longer
  fits a line (a long ride turned into a short snap), that line changes, and the groove goes on the listening page.
- **Only the lofi side knock of the knocks (question 4).** The coin, the jump and the tape dip stay.
- **The lofi texture stays as it is (question 5).** No change and no check in this PRD.
- **Ways of playing are decided per slot (question 6).** No rule up front; each is judged on the page.
- **Tone by strength in lofi only (question 7).** 8-bit stays loudness only, as on old consoles. Each WAV on the
  page has a soft and a hard strike.
- **No link between the slots of the two worlds (question 8).** Each world picks its best 8 and orders them
  freely.
- **Speaker and headphones count the same (question 9).** A sound passes only if it is good on both. As much as
  possible is finished on the Mac; the Orba's small speaker is kept in mind there: no deep sub bass that only
  headphones can play.
- **One pair of confirmation sounds for both worlds (question 10).** The same sound means the same thing in every
  pattern.
- **The click of a first take joins the confirmation round (question 11),** one for both worlds, so the looper's own
  sounds fit together.
- **Round 1, the unclear notes:** the acid bass stays (its note was meant for lofi); a clap candidate
  for 8-bit drum 7; the saxophone and the Rhodes lead are candidates next to all 8 lofi leads, and Frederik picks
  their slot after he hears them; the lofi kit gets the open hi-hat on pad 4, the shaker on pad 7, no finger snap;
  the free slots get Claude's candidates (see [The selection](#the-selection)).
- **Round 2, the unclear notes:** the Rhodes lead takes the kalimba's slot; the chip brass goes; lofi
  bass slot 5 gets new candidates (Rhodes bass, round triangle, muted synth).
- **Round 3:** the picked chip bass stays (its "drop" had no note); the plucky synth stays, less
  present. The selection is final.
- **Closed without the Orba test (Frederik).** The Mac rounds are the check; a problem on the Orba gets
  a follow-up PRD.
- **Feedback on a local listening page, saved as JSON in the repo.** Many sounds and many rounds: a page is faster
  than WAV files and chat, and Claude reads the feedback directly. Local, not a hosted page: no audio leaves the Mac.
  The final check stays on the Orba.

## Open questions

None. Question 12 is answered by the pick: the wood rattle has no pitch.
