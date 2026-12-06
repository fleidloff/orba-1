# Looper PRD 0011: voice leading for the lofi keys

- Status: done, checked by Frederik in daily use of `looper`. Built on `feat/looper-prd-0011-voice-leading`; the WAVs by ear (M3) and the
  Orba test (M4) waived; F3, F5 and F6 replaced by [looper PRD 0015](0015-predictable-voice-leading.md)
- Owner: Frederik
- Changes: [looper PRD 0007](0007-lofi-mode.md) (the open voicing), [looper PRD 0010](0010-lofi-chord-roots.md)
  (pad 8: only the root is one octave over pad 4)
- Changed by: [looper PRD 0015](0015-predictable-voice-leading.md) (F3, F5, F6: an anchor, the I in 1st inversion,
  in place of the chord before and its reset; `keys_lead` went into `keys_chord`)
- Touches: `firmware/looper/keys.c/h` (the voice leading), `firmware/looper/loop.c` (the chord before, the reset),
  `firmware/looper/voices.c` (the gains of the lofi keys, only if F8 needs it), `tools/test_looper.c`,
  `tools/render_looper.c`, `spec/looper/prds/0007-lofi-mode.md`, `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`

## Problem

In lofi patterns (5–8), every keys chord plays the same open voicing: the root on its step, the third note in the
octave over it, the other notes one octave higher (looper PRD 0007, 0010). So the shape of a chord is fixed, and
the shape moves up and down with the root. From one chord to the next, all upper notes jump.

For root D, Ionian, flat (the 7th chords), the upper notes of I → I' (pad 8) → vi → IV → V → I move 55 semitones in
total. The step 8 chord reaches C♯6 (open question 1 of looper PRD 0010: maybe too bright).

A keyboard player does not play chords this way. The left hand plays the root, and the right hand keeps the notes
that two chords share and moves the others to the nearest chord tone. This is voice leading.

[minichord](https://github.com/BenjaminPoilve/minichord) added automatic voice leading in
[PR 147](https://github.com/BenjaminPoilve/minichord/pull/147): each chord keeps its notes, but takes the octaves
that move its voices the least from the chord that sounds, within a range around root position. After a pause, the
chord plays in root position again. A "strict" setting also avoids parallel fifths and octaves
([PR 183](https://github.com/BenjaminPoilve/minichord/pull/183)). Their measurement: from 21.4 to 4.4 semitones of
movement for each change.

## Goal

1. In lofi patterns, the keys chords flow into each other: the upper notes move as little as possible, and the root
   stays on its step.

## Users

| User | Wants |
| --- | --- |
| Frederik | lofi chords that sound as a keyboard player plays them, smooth and warm, not jumpy, not too bright |

## User stories

1. I play pads 5, 2, 4 (ii, V, I) in a lofi pattern. The notes on top stay near each other; only the bass moves
   much.
2. I record a progression, stop, and record it again. The second take sounds the same as the first.
3. I hold a chord and tilt (looper PRD 0005). The new chord also moves the fewest notes.

## Scope

### In scope

- The octaves of the upper notes of a lofi keys chord (all notes but the root), chosen from the chord before.
- The chord before, and when it resets.

### Out of scope

- The notes of a chord (its tones, the tilt table, flat and right swapped), and the root on its step (looper PRD
  0010).
- The 8-bit chords, scale 8 (single notes), the preview of the keys in the menu.
- Strict voice leading (no parallel fifths): parallel chords are part of the lofi sound.
- A way to turn it off: always on in lofi patterns.
- The playback of the loop: it plays the recorded notes, as before.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | In lofi patterns, the root of a keys chord stays as in looper PRD 0010: the lowest note, `base` + the step. |
| F2 | The upper notes keep the tones of the chord: none lost, none twice. Only their octaves change. |
| F3 | The octaves are the ones with the least movement from the upper notes of the chord before: the sum of the semitones from each new note to the nearest note before, plus from each note before to the nearest new note (so a triad after a 7th chord works too). A tie takes the lower voicing. |
| F4 | The upper notes stay above the root and within `base + 7` to `base + 24` (for root D: A3 to D5; proposal, set by ear). Above the root, the window is never less than 12 semitones, so every tone has a place. |
| F5 | The chord before is the last keys chord struck live: a pad, or a held chord that follows the tilt (looper PRD 0005). The loop's playback is not the chord before. |
| F6 | When no keys pad was held for 2 bars at the pattern's tempo (80 BPM: 6 s), and after a change of pattern, scale or root, the chord before is the tonic: pad 4 flat, in the open voicing. So the first chord of a take is the same every time. |
| F7 | The loop records the notes as they sound. The playback, the saved loops and their format do not change. |
| F8 | The 8 lofi keys sounds stay equally loud: −34.4 dB(A) each (the phrase I vi IV V of `tools/render_looper.c`). If the new register moves a level by more than 0.5 dB, its gain in `lofi_keys` is trimmed, as in looper PRD 0010. |
| F9 | The 8-bit chords, scale 8 and the preview do not change. |
| F10 | The voice leading runs at the strike in the main loop, not in the audio interrupt. At most 8 voicings are tried (3 upper notes, each with at most 2 places in the window). `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F7, F9 in `tools/test_looper.c` (the progression below, a triad after a 7th chord, pad 8, the reset, a held chord that tilts) | the checks fail on `main` |
| M2 | F1–F10 in `keys.c` and `loop.c` | the checks before a push pass |
| M3 | the WAV `build/host/looper/lofi/keys_led.wav`: the progression below, first in the open voicing, then voice-led; `song.wav` against `song_before_0011.wav` | Frederik by ear on the Mac |
| M4 | `loop` on the Orba, a lofi pattern | Frederik plays a progression, records it twice |

The progression of M1 and M3 (root D, Ionian, flat), from the prototype:

| Pad | Chord | Open voicing (today) | Voice-led |
| --- | --- | --- | --- |
| 4 | I | D3 A3 F♯4 C♯5 | D3 A3 F♯4 C♯5 |
| 8 | I' | D4 A4 F♯5 C♯6 | D4 F♯4 A4 C♯5 |
| 7 | vi | B3 F♯4 D5 A5 | B3 F♯4 A4 D5 |
| 6 | IV | G3 D4 B4 F♯5 | G3 F♯4 B4 D5 |
| 2 | V | A3 E4 C♯5 G♯5 | A3 E4 G♯4 C♯5 |
| 4 | I | D3 A3 F♯4 C♯5 | D3 F♯4 A4 C♯5 |

The upper notes move 55 semitones in the open voicing and 14 voice-led. In 3 more progressions (ii V I vi, I vi IV
V, vi IV I V): 28 → 13, 25 → 11, 30 → 12. The highest note is D5 in place of A5 or C♯6.

## Decision records

Taken with Frederik:

- **Pad 8 keeps the upper notes of the chord before, the root one octave higher.** Frederik: "fine and actually
  cool". After pad 4, pad 8 plays D4 F♯4 A4 C♯5: the same upper notes over a higher root, a close position of the
  first chord. Goal 1 of looper PRD 0010 ("pad 8 is one octave over pad 4") now holds for the root only.
- **Always on in lofi patterns, no way to turn it off.** Setup and the keys menu use all 8 pads, and a toggle would
  need a new saved byte. Off has no musical use in lofi: the jumps and the C♯6 that this PRD removes. If it is missed
  in daily use, a follow-up PRD adds a toggle.
- **No voice leading in 8-bit patterns.** Frederik: their narrower chords without voice leading are "more 8 bit
  style". They keep `base .. base + 17` (looper PRD 0001).
- **F8: lofi keys gains 1, 2 and 5 trimmed.** Voice-led, the phrase measured −35.1, −35.1, −34.2, −34.9, −33.4,
  −34.9, −34.5, −34.2 dB(A). The 3 sounds off by more than 0.5 dB are trimmed (sounds 1 and 2 by +0.7 dB, sound 5 by
  −1.0 dB): now −34.4, −34.4, −34.2, −34.9, −34.4, −34.9, −34.5, −34.2.
- **2 bars are 8 beats.** The reset counts 4/4 bars (at 80 BPM: 6 s), also in a loop of 3/4 bars.
- **The reset after 2 bars without a keys pad, at the pattern's tempo.** In place of 2 s: at 80 BPM one bar is 3 s,
  so one short chord a bar would reset every chord. 2 bars keep a chord every bar or every 2 bars led; a pause
  between takes still resets.

The proposals for Frederik:

- **The root stays on its step, only the upper notes are led.** Proposal. The keys root is the left hand. It keeps
  the bass line of looper PRD 0010 and stays under the upper notes. A full voice leading with inversions (as
  minichord) would move the root too, and the lofi chords would lose their low note.
- **No strict mode.** Proposal. Parallel fifths are part of the lofi sound, and the window already keeps the notes
  near each other.
- **A reset to the tonic, not to the open voicing of the chord.** Proposal. The open voicing of pad 8 reaches C♯6,
  over the window. The tonic as the chord before puts the first chord near the middle of the window, and the same
  progression gives the same voicings in every take.

## Open questions

None.
