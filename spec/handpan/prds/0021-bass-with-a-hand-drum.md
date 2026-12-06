# PRD 0021: The band's bass with a hand drum: low roots, high notes, a walk through the scale

- Status: done, checked by Frederik on the Orba ("that's it"), on `feat/prd-0021-bass-with-a-hand-drum`
- Owner: Frederik
- Changes: [PRD 0003](0003-handpan-with-9-notes.md) (Bass: the root rule while a drum is picked),
  [PRD 0018](0018-hand-drums.md) (F12: the band's bass while a drum is picked)
- Touches: `firmware/handpan/drums.c`, `firmware/handpan/drums.h` and `firmware/shared/audio.c` (F14: the bass into the room),
  `firmware/handpan/bass.c` and `firmware/handpan/bass.h` (drum mode: the octave of each note, the walk, the usable
  roots from the scale mask), `firmware/handpan/play.c` (`set_sound` tells the bass about drum mode),
  `tools/render_drums.c` (new checks), `tools/render_handdrum.c` (grooves with the new bass), CLAUDE.md

## Problem

While a hand drum is picked (sound 6, 7 or 8, PRD 0018), the band's bass is the only tuned voice. It plays in
handpan sound 1 (PRD 0018 F12).

1. **The bass is low.** Its root folds into D2..C#3 (73–139 Hz, `BASS_LOW`). The fifth and the octave go up to C#4.
   The speaker drops D2 (PRD 0003, experiment PRD 0009), so on the speaker the bass sounds thin.
2. **One octave higher collides with the drums.** One octave up gives D3..C#4 (147–277 Hz). The drum strokes are in
   the same range: bass 120–227 Hz, tone 180–340 Hz (`hand_defs` in `drums.c`). The drums are not tuned to the key.
3. **The root never moves.** The bass root moves only when you play a note on beat 1 or 3 (`bass_follow`). With a
   drum picked the whole top is a drum and plays no notes. The bass stays on the Ding's root for the whole song.

## Goal

1. With a hand drum picked, the bass sounds like a second handpan player: a low root, high notes above the drums,
   and a slow walk through the tones of the scale.

## Users

| User | Wants |
| --- | --- |
| Frederik | to drum along with a band that has a melody and harmony, not only a low root |

## User stories

1. I pick the djembe and turn on the drums and the bass. The low root plays on its beats. The other notes of the
   pattern play high, above the drums, also on the speaker.
2. After 2 bars the bass moves to another tone of the scale, after 2 more bars to a third. In bars 7 and 8 it is
   home on the root again, and the drum fill leads back to bar 1.
3. The next 8 bars walk a different way.
4. I pick a handpan sound again. The bass plays as before and follows my notes.

## Scope

### In scope

- The octave of each bass note while a drum is picked (low + high).
- An automatic walk of the bass root while a drum is picked.

### Out of scope

- The bass with a handpan sound picked (sounds 1 to 5). It stays as in PRD 0003 and 0005.
- New bass patterns. The 8 patterns and their variation (PRD 0005) stay.
- Tuning the hand drums to the key.
- The fifth from a followed root that is not in the scale (for example E in Kurd plays B). This is the same today
  with a handpan sound picked. See open question 4.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Drum mode: the rules below apply only while a hand drum is picked (sound 6–8). With a handpan sound picked, the bass plays exactly as today. |
| F2 | Low + high: a root note of a pattern (degree R) plays low, in D2..C#3 as today. Every other note (the fifth, the octave, the scale tones) plays in one fixed octave, D4..C#5: its pitch folded into D2..C#3, plus 24 semitones. A root on beat 1 or 3 plays low and high together (Frederik, test 1). |
| F3 | The variation of PRD 0005 stays: every second pass, one note of the pattern becomes the octave and so plays high. Patterns 1 and 2 (only roots) thus play a high note every 4 bars. |
| F4 | Usable roots: the scale tones whose fifth (+7 semitones) is also in the scale, folded into D2..C#3. The bass finds them from the scale mask in `bass_key`, without a table. Every scale has at least 3 (table below). |
| F5 | The walk: the 8-bar phrase has 4 roots, one per 2-bar pass. Bars 1–2 and 7–8: the home root (the Ding, folded into D2..C#3). Bars 3–4 and 5–6: two other usable roots, not the home root and not the same as each other. |
| F6 | A new walk each phrase: the two roots are picked at random from the usable roots. Two phrases in a row never have the same walk (with 2 other usable roots, the order swaps). |
| F7 | A root changes at the first step of a pass. A struck note rings out with its pitch, as today. The bass rests under the fill, as today. |
| F8 | A change of the scale or the root applies at once, as today: the bass goes to the new home root, the walk goes on from the next pass. Picking a drum applies at once; the walk starts with the next pass. Picking a handpan sound sends the root home at once. |
| F9 | The high notes have about the same A-weighted level as the low notes: gain 0.63 (−4 dB) on the high notes (−6 dB was a little quiet on the Orba, Frederik, test 1). The voice is handpan sound 1, struck at position 0.2, as today. |
| F10 | Flash: the change costs at most 200 bytes in `orba` (proposal). **Measured: 352 bytes**, see M2. |
| F11 | Audio load: the busy case (band, ambience, room, fast drumming) stays under 40 % (ADR 0007). The bass keeps its 6 voices. |
| F12 | Host checks in `render_drums`, for each scale and pattern over 16 phrases in drum mode: every bass note is in the scale; root notes in D2..C#3, other notes in D4..C#5; a root on beat 1 or 3 with the same root two octaves up; bars 1–2 and 7–8 on the home root; bars 3–4 and 5–6 on usable roots, not home, different; no two phrases in a row with the same walk. With a handpan sound picked, the bass trace is the same as on `main`. |
| F13 | WAVs for the ear: `render_handdrum` writes each drum's groove with the new bass. |
| F14 | The bass goes into the room (the reverb), also with a handpan sound picked; the drums and the ambience stay dry. `drums_render` adds the bass to a buffer of its own; `audio.c` passes the room's input. |

### Usable roots (F4), root D

| Scale | Roots the walk can use |
| --- | --- |
| Kurd | D, F, G, A, A#, C |
| Celtic minor | D, F, G, A, C |
| Dorian | D, E, F, G, A, C |
| Equinox | D, F, A, A# |
| Akebono | D, A, A# |
| In | D, D#, G |
| Hijaz | D, D#, G, C |
| Phrygian (Mixolydian since [PRD 0028](0028-simpler-handpan.md): D, E, G, A, B, C) | D, D#, F, G, A#, C |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | the checks of F12 in `render_drums` | they fail on `main` |
| M2 | F1–F9 in `bass.c`, `play.c`; F13 | all host checks pass; WAVs in `build/host/handdrum/` |
| M3 | Frederik listens to the grooves | the level of the high notes and the walk, by ear; F10 (352 bytes) accepted or not |
| M4 | `play` on the Orba: the busy case, flash | F10, F11 |
| M5 | Frederik plays `orba` with a drum and the band | by hand |

## Progress

| M | Result |
| --- | --- |
| M1 | The checks of F12 in `render_drums`. On `main` they do not build (no `bass_drum_mode`). F1 compares an FNV hash of the bass trace (Kurd, patterns 1–8, 2 phrases) with the hash of the `bass.c` of `main` (`2a291f3`): `85c4bd1b` |
| M2 | `bass_drum_mode` (`bass.c`), called from `set_sound` (`play.c`). All host checks of CLAUDE.md pass, `make -C firmware/handpan` builds. Walks over 16 phrases × 8 patterns: Kurd 20 different, Celtic minor 12, Dorian 20, Equinox 6, Akebono 2, In 2, Hijaz 6, Phrygian 20. Kurd, pattern 4: D-A-F-D, D-C-G-D, D-A-G-D, D-A-C-D, D-G-C-D, D-C-G-D. Level of one note (handpan sound 1, strength 0.55, A-weighted, first 0.5 s), against D2: A2 +3.6 dB, D3 +5.6 dB, D4..D5 +7.8 to +9.0 dB, then falling (E5 +6.7, G5 +3.9, B5 −4.9 dB: the mallet pulse filters the high notes); hence F2's fixed octave and F9's gain 0.5. Flash: `orba` 48,436 bytes, **716 free** (`main` with PRD 0020: 48,084, so +352 bytes; F10 not met). The walk runs at `-Os` (`NOT_PER_SAMPLE`, once per pass); the rest (+96 bytes) is in `bass_step`. WAVs in `build/host/handdrum/`: `<drum>_groove.wav` (16 bars, band pattern 4, bass pattern 4, Kurd on D), `djembe_groove_bass_1..8.wav` (each bass pattern), `djembe_groove_before.wav` (bass pattern 4 as with a handpan sound). Not on the Orba yet |
| M2b | F14 (Frederik): the bass into the room. All host checks pass; `orba` 48,488 bytes, **664 free** (+52). The WAVs of `render_handdrum` have no room; listen on the Orba |
| M5 | test 1, `orba` on the Orba, by ear (Frederik): "The lows are great, also with room." The high notes a little louder, and the high notes also on beats 1 and 3, with the low root: "Bass and high together sounds nice." Changed: `HIGH_GAIN` 0.5 → 0.63 (+2 dB); a root on beat 1 or 3 strikes its high octave too (drum mode only; the handpan-mode hash unchanged). All host checks pass; `orba` 48,544 bytes, **608 free** (+56). Test 2: Frederik flashed this build (48,544 bytes) and played it: "that's it". **Not measured:** the busy case with `play` (F11, M4); the bass adds no voices, but it now feeds the room |

## Decision records

Taken with Frederik:

- **Low + high, not one octave up.** One octave up puts the bass on the drum strokes (120–340 Hz). The low root
  stays below the drums. The other notes go two octaves up, the range of real handpan tone fields, between the drum
  tones and the slaps. Frederik: "That makes the most sense."
- **The root walks every 2 bars and is home in bars 7–8.** With a drum picked there are no notes to follow. One
  root per pattern pass; the fill leads home to bar 1.
- **Only roots whose fifth is in the scale.** The patterns play the fifth as +7 semitones, not as a scale tone.

- **The bass goes into the room** (Frederik, after M2): PRD 0003 kept it dry so that the low bass would not get
  muddy, with the echo still in the room. The echo went with PRD 0018, and the reverb makes the bass sound like the
  handpan it is. Also with a handpan sound picked.

Taken while building, for Frederik's review:

- **The high notes in one fixed octave, D4..C#5, not two octaves above each root.** Above about E5 the handpan voice
  gets quieter fast (M2), and two octaves above a root of C3 would reach C6. A real handpan also has its tone fields
  at fixed pitches. This answers open question 1, unless the WAVs say otherwise.

## Open questions

1. ~~Two octaves up (D4 to C6) or a bit lower?~~ One fixed octave, D4..C#5 (decision above); check by ear (M3).
2. A random walk, or a few fixed progressions (for example i–VI–VII–i, D – A# – C – D in Kurd)? Proposal: random,
   as the band of PRD 0005.
3. Patterns 1 and 2 play a high note only every 4 bars (F3). Enough, or more?
4. Should a followed root with a handpan sound also play only in-scale fifths? Not in this PRD; a separate change.
