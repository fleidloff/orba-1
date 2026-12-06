# Looper PRD 0010: lofi chord roots rise with the step

- Status: done, checked by Frederik (M3 and M4 waived: changes go to a follow-up PRD)
- Owner: Frederik
- Changes: [looper PRD 0007](0007-lofi-mode.md) (the root range of the open voicing)
- Touches: `firmware/looper/keys.c/h`, `firmware/looper/voices.c` (the gains of the lofi keys), `tools/test_looper.c`,
  `spec/looper/prds/0007-lofi-mode.md`, `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`

## Problem

In lofi patterns (5–8), the chords of pads 2, 7, 1 and 8 (steps 5, 6, 7 and 8) sound lower than the chords of pads
4, 5, 3 and 6 (steps 1–4). The open voicing of looper PRD 0007 keeps the chord root from `base - 5` to `base + 6`
(for root D: A2 to G♯3). A root above that moves one octave down. For root D, flat:

| Pad | Step | Lofi chord today |
| --- | --- | --- |
| 4 | 1 | D3 A3 F♯4 C♯5 |
| 5 | 2 | E3 B3 G4 D5 |
| 3 | 3 | F♯3 C♯4 A4 E5 |
| 6 | 4 | G3 D4 B4 F♯5 |
| 2 | 5 | A2 E3 C♯4 G♯4 |
| 7 | 6 | B2 F♯3 D4 A4 |
| 1 | 7 | C♯3 G3 E4 B4 |
| 8 | 8 | D3 A3 F♯4 C♯5 (the same as pad 4) |

Step 4 to step 5 falls 10 semitones. Pad 8 plays the same chord as pad 4. The window of one octave is too narrow for
chords that span 2 octaves: they all overlap in the same range, and the low roots A2 to C♯3 make them muddy.

The 8-bit patterns (1–4) do not have this problem: their roots rise from D3 to D4.

## Goal

1. In lofi patterns, a higher step plays a higher chord, as in 8-bit patterns. Pad 8 is one octave over pad 4.

## Users

| User | Wants |
| --- | --- |
| Frederik | lofi chords that go up with the scale, open and clear, not muddy |

## User stories

1. I play pads 4, 5, 3, 6, 2, 7, 1, 8 in a lofi pattern. The chords go up step by step.
2. I play pad 8. I hear the chord of pad 4 one octave higher.

## Scope

### In scope

- The root of a lofi chord: the root of the pattern plus the step, from `base` to `base + 12`, with no octave fold.

### Out of scope

- The open voicing shape (the root, the third note in the octave over it, the others one octave higher).
- The 8-bit chords, the swap of flat and right, the keys base note (D3 for root D).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | In lofi patterns, the root of a chord is the root of the pattern plus the step of the scale: from `base` (step 1) to `base + 12` (step 8), for every scale and tilt. For root D: D3 to D4. |
| F2 | The open voicing shape of looper PRD 0007 stays: the other notes within 2 octaves over the root, no note twice. |
| F3 | A held chord that follows the tilt (looper PRD 0005) uses the same rule. |
| F4 | The 8-bit chords do not change. |
| F5 | The 8 lofi keys sounds stay equally loud: −34.4 dB(A) each (the phrase I vi IV V of `tools/render_looper.c`, the loudest 400 ms), as before this PRD. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F4 in `tools/test_looper.c` | the lofi checks fail on `main` |
| M2 | F1–F4 in `keys.c`, F5 in `voices.c` | the checks before a push pass |
| M3 | the WAVs: `build/host/looper/lofi/keys_tilts.wav` (the 8 steps, then the 8 tilts) and `song.wav`, against `keys_tilts_before_0010.wav` and `song_before_0010.wav` | Frederik by ear on the Mac: the chords rise, step 8 not too bright |
| M4 | `loop` on the Orba, a lofi pattern | Frederik plays the 8 pads |

## Decision records

Taken with Frederik:

- **The lofi keys gains trimmed back to −34.4 dB(A).** The higher chords moved the 8 sounds from −34.4 to −32.7 …
  −35.3 (the nylon strum 1.7 dB louder, the felt piano 0.9 dB quieter). Each gain in `lofi_keys` is scaled by the
  difference: from −1.7 dB (nylon strum) to +0.9 dB (felt piano).
- **No octave fold for the lofi root.** A wider window that still folds (an upper limit from `base + 7` to
  `base + 11`) folds the highest steps again: pad 8 would play pad 4's chord. Steps 1–8 span `base` to `base + 12`, so
  an upper limit of `base + 12` is the same as no fold. This replaces "the root from A2 to G♯3" and "a change of chord
  moves to the nearest voicing" of looper PRD 0007 for the root.

## Open questions

1. Step 8 with a maj7 reaches C♯6 (root D). Too bright on the speaker? If so: a lower keys base for lofi. Answered by
   [looper PRD 0011](0011-voice-leading.md): the voice-led upper notes stay at D5 or lower.
