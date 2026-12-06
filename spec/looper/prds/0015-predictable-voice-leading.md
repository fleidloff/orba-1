# Looper PRD 0015: Predictable voice leading for the lofi keys

- Status: done, checked by Frederik on the Orba ("works for me")
- Owner: Frederik
- From: Frederik, ("predictable voice lead anchored to the 1st inversion of root", as reface-cp PRD 0016
  in `fm1-reface-cp`)
- Changes: [looper PRD 0011](0011-voice-leading.md) (F3, F5, F6: the chord before and its reset go; the anchor takes
  their place)
- Touches: `firmware/looper/keys.c/h` (the anchor in the lofi branch of `keys_chord`, `keys_lead` and `struct lead`
  go), `firmware/looper/loop.c` (`lead`, `keys_free_at` and the 2-bar reset go), `firmware/looper/voices.c` (the gains of
  the lofi keys, only if F8 needs it), `tools/test_looper.c`, `tools/render_looper.c`,
  `spec/looper/prds/0007-lofi-mode.md`, `spec/looper/prds/0011-voice-leading.md`, `spec/looper/docs/architecture.md`,
  `firmware/looper/CLAUDE.md`

## Problem

Looper PRD 0011 voices each lofi keys chord from the chord before. So a pad's notes depend on what played before it.
The same pad can play two voicings within a few seconds. Root D, Ionian, flat (7th chords), `keys.c` as on `main`:

| Pads | The chord | Plays |
| --- | --- | --- |
| 4 first in a take | I | D3 **A3 F♯4 C♯5** |
| 4 after 2 (V) | I | D3 **F♯4 A4 C♯5** |
| 6 after 4 (I, first) | IV | G3 **B3 F♯4 D5** |
| 6 after 7 (vi) | IV | G3 **F♯4 B4 D5** |

A player cannot learn what a pad plays. The 2-bar reset (PRD 0011 F6) makes the first chord of a take the same, but
not the chords after it, and not the first I against the later ones.

## Goal

1. In lofi patterns, a keys chord's notes depend only on the pad, the tilt, the scale and the root. Never on what
   played before.
2. The chords still flow: in the progressions of PRD 0011, the upper notes move no more than with PRD 0011.
3. The chords sit around the I chord in 1st inversion: the root in the left hand, the 3rd at the bottom of the right
   hand (root D: D3, F♯4 A4 C♯5).

## Users

| User | Wants |
| --- | --- |
| Frederik | each chord to sound the same each time it comes back, so he can learn and repeat a progression |

## User stories

1. I play pads 4, 5, 4, 2, 4 in a lofi pattern. Each I is D3 F♯4 A4 C♯5, also the first one.
2. I play I vi IV V, then IV again after I. The IV is G3 F♯4 B4 D5 both times.
3. I hold a chord and tilt (looper PRD 0005). The new chord is the one its pad and tilt always play.

## Scope

### In scope

- The octaves of the upper notes of a lofi keys chord (all notes but the root), chosen against a fixed anchor.
- The removal of the chord before, its reset after 2 bars and after a change of pattern, scale or root.

### Out of scope

- The notes of a chord (its tones, the tilt table, flat and right swapped), and the root on its step (looper PRD
  0010).
- The window of PRD 0011 F4 (`base + 7` to `base + 24`, above the root): it stays.
- The 8-bit chords, scale 8 (single notes).
- A setting (off, free, root, 2nd inversion as on the reface-cp): no free control (PRD 0011, decision 2). Always on in
  lofi patterns.
- The playback of the loop: it plays the recorded notes, as before.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The root of a lofi keys chord stays as in looper PRD 0010: the lowest note, `base` + the step. |
| F2 | The upper notes keep the tones of the chord: none lost, none twice. Only their octaves change, within the window of PRD 0011 F4. |
| F3 | The anchor is the I chord with the same tilt (step 1, after flat and right are swapped), its upper notes as a close stack in the octave over the root: `base + 12` + each interval mod 12 (Dmaj7 on D3: F♯4 A4 C♯5; D triad: F♯4 A4). This is the 1st inversion of the I: the root is in the left hand, the right hand starts on the 3rd. |
| F4 | A chord takes the octaves with the least distance to the anchor: the cost of PRD 0011 F3 (each new note to the nearest anchor note, plus each anchor note to the nearest new note), measured against the anchor, not the chord before. A tie takes the lower voicing. |
| F5 | No memory: a pad with the same tilt, scale and root plays the same notes, whatever played before. This holds for a held chord that follows the tilt (looper PRD 0005) too. |
| F6 | The I chord (pad 4) plays its anchor. Pad 8 plays the anchor over the root one octave higher (D4 F♯4 A4 C♯5), as PRD 0011 decided. |
| F7 | The loop records the notes as they sound. The playback, the saved loops and their format do not change. |
| F8 | The 8 lofi keys sounds keep their levels (the phrase I vi IV V of `tools/render_looper.c`, loudest 400 ms). If a level moves by more than 0.5 dB from today's, its gain in `lofi_keys` is trimmed, as in looper PRD 0011. |
| F9 | The 8-bit chords and scale 8 do not change. |
| F10 | The voicing runs at the strike in the main loop, at most 8 voicings tried, as PRD 0011 F10. `keys_lead`, `struct lead`, `lead` and `keys_free_at` go. `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F7, F9 in `tools/test_looper.c`: the progression below, the examples of the problem, pad 8, a held chord that tilts, and every pair of pads × tilts × scales: X alone and X after Y play the same notes | the checks fail on `main` |
| M2 | F1–F10 in `keys.c` and `loop.c`; PRD 0011's checks of the chord before go | the checks before a push pass |
| M3 | `build/host/looper/lofi/keys_led.wav` and `song.wav` against today's | Frederik by ear on the Mac |
| M4 | `loop` on the Orba, a lofi pattern: a progression twice, a chord that comes back, a held chord that tilts. Also PRD 0011 M4 | Frederik |

The progression of PRD 0011 (root D, Ionian, flat), measured with a prototype:

| Pad | Chord | PRD 0011 (from the chord before) | Anchored |
| --- | --- | --- | --- |
| 4 | I | D3 A3 F♯4 C♯5 | D3 F♯4 A4 C♯5 |
| 8 | I' | D4 F♯4 A4 C♯5 | D4 F♯4 A4 C♯5 |
| 7 | vi | B3 F♯4 A4 D5 | B3 F♯4 A4 D5 |
| 6 | IV | G3 F♯4 B4 D5 | G3 F♯4 B4 D5 |
| 2 | V | A3 E4 G♯4 C♯5 | A3 E4 G♯4 C♯5 |
| 4 | I | D3 F♯4 A4 C♯5 | D3 F♯4 A4 C♯5 |

The movement of the upper notes (each new note to the nearest note before), over 6 progressions (this one, ii V I vi,
I vi IV V, vi IV I V, I IV V I, ii V I):

| Anchor | Ionian 7ths | Dorian 7ths | Largest step | Ionian triads | Largest step |
| --- | --- | --- | --- | --- | --- |
| PRD 0011 (from the chord before) | 61 | 66 | 3 | 85 | 4 |
| **1st inversion: 3rd at the bottom (F♯4 A4 C♯5)** | **55** | **58** | **3** | 91 | 5 |
| 3rd inversion: 7th at the bottom (C♯4 F♯4 A4) | 60 | 64 | 4 | – | – |
| 2nd inversion: 5th at the bottom (A3 C♯4 F♯4) | 88 | 83 | 7 | 85 | 4 |
| the open voicing of PRD 0007 (A3 F♯4 C♯5) | 104 | 115 | 7 | 85 | 4 |

The highest note stays D5. The top notes sit around C♯5, as with PRD 0011.

## Decision records

Taken with Frederik:

- **No memory, as reface-cp PRD 0016.** Frederik: "I like predictability". A pad is a fixed voicing, as a chord
  chart is.
- **The 1st inversion for all chords, triads too.** Frederik: "1st inversion for all". One rule. A triad (tilt right)
  moves a little more than with PRD 0011 (91 against 85 in Ionian, largest step 5 against 4); the open 2nd inversion
  (D3 A3 F♯4) would move as today.
- **The preview of the keys in the menu plays the anchor.** Frederik: "Yes, play the anchor". The preview (step 1,
  flat) plays D3 F♯4 A4 C♯5 in place of the open voicing D3 A3 F♯4 C♯5, as pad 4 does.

The proposals for Frederik:

- **The anchor is the 1st inversion of the I.** Proposal, as Frederik asked, and the best of the four anchors: with
  7th chords it moves less than PRD 0011 (55 against 61 in Ionian, 58 against 66 in Dorian), the largest step stays 3
  semitones, and the register stays where PRD 0011 put it. On the Orba the root is the left hand, so the right hand
  has no root: its "1st inversion" starts on the 3rd. The 3rd inversion (7th at the bottom) is 4 semitones darker but
  puts close notes near C4 over a low root, which gets muddy on a Rhodes.
- **The anchor follows the tilt.** The I chord with the same tilt, as the reface-cp builds its anchor with the same
  CHORDS. A fixed Dmaj7 anchor for all tilts pulls the triads up (102 in Ionian, largest step 7).
- **The window of PRD 0011 stays.** It keeps every note above the root and at most 2 places a note. The anchor sits
  inside it for every root and tilt (`base + 14` to `base + 23`), so it never excludes the anchor, unlike the window of the
  reface-cp.
- **The voicing moves into `keys_chord`.** With no memory, the lofi branch of `keys_chord` voices each chord at once.
  `keys_follow` (a held chord that tilts) and the preview in the menu then need no extra call.

## Open questions

None.

## Results

M1: the new checks in `tools/test_looper.c` fail on `main` (8 FAIL, a movement of 183 and 170 for the open
voicings measured without the memory).

M2, on `feat/looper-prd-0015-predictable-voice-leading`:

- `keys.c`: the lofi branch of `keys_chord` voices the upper notes towards the anchor (`lead`, the search of PRD 0011
  with the anchor in place of the chord before). `keys_lead`, `struct lead`, `lead`, `keys_free_at` and the 2-bar reset
  are gone. `keys_follow` and the preview need no change.
- `tools/test_looper.c`: the progression, the triads, a held chord that tilts and back, every scale × step × tilt
  (tones, root, window), the I as its anchor and pad 8 over it, the movement: Ionian 55, Dorian 58 (PRD 0011: 61, 66).
  All checks pass.
- F8: lofi keys dB(A) before −34.6 −34.3 −34.4 −34.9 −35.1 −34.8 −34.7 −34.2, after −34.4 −34.3 −34.8 −35.0 −35.3 −34.8
  −34.7 −34.2. The largest change is 0.4 dB (sound 3): no gain trimmed.
- `loop.elf` 50,732 and `looper.elf` 50,068 bytes of 64 KB. `make -C firmware/handpan` unchanged.
- M3, the WAVs by ear: not reported; Frederik went to the Orba at once.

M4: `loop` on the Orba, a lofi pattern. Frederik: "works for me".
