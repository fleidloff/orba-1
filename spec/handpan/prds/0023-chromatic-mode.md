# PRD 0023: Chromatic mode on scale 8

- Status: done, checked by Frederik on the Orba ("That was it"), on `feat/prd-0023-chromatic-mode`; removed by [PRD 0028](0028-simpler-handpan.md): leads and 8-bit live in the looper
- Owner: Frederik
- From: [experiment PRD 0011](../experiment-prds/0011-chromatic-mode.md) (tests 1 to 3, `probe_chromatic`, on
  `feat/exp-0011-chromatic`)
- Changes: [PRD 0003](0003-handpan-with-9-notes.md) (Scales: scale 8 is chromatic, Phrygian goes),
  [PRD 0011](0011-rain-stick.md) (no rain stick on scale 8),
  [PRD 0021](0021-bass-with-a-hand-drum.md) (the band's steps on scale 8)
- Touches: `firmware/handpan/chromatic.c` and `chromatic.h` (the zone, the tilt without atan2), `firmware/handpan/handpan.c` and
  `handpan.h` (scale 8, `handpan_flat`), `firmware/handpan/play.c` (the hooks, the octave flash, the log in `play`),
  `firmware/handpan/rainstick.c` and `rainstick.h` (`rain.g`, the low-passed gravity), `firmware/shared/board.c` (`memcpy` and co.
  kept for LTO), `firmware/handpan/Makefile` (`chromatic.c` in COLD, `-flto` for COLD, no `probe_chromatic`),
  `firmware/shared/audio.c` (the rain stick always again), [ADR 0010](../adrs/0010-link-time-optimization-for-the-main-loop.md)
  (new, accepted), `tools/render_chromatic.c` and `chromatic_data.h`, `tools/render_handpan.c` (scale 8, the hash),
  `tools/read_status.py` (no image 27), `README.md`, `docs/manual.md`, `docs/development.md`,
  `spec/handpan/docs/architecture.md`, PRD 0003 (Scales), CLAUDE.md

## Problem

Each pad plays one note of the scale, so a melody can use only 8 notes and one octave. Frederik wants to play
leads: a major or a minor melody, every semitone, more than one octave.

Experiment PRD 0011 tried it in the test image `probe_chromatic`. It works: 2 of 79 strikes in the wrong zone in
test 1 (none in the replay after the threshold change), 50 of 50 inner strikes on the other pads in test 2, and
normal play kept the tilt within ±20° while a tilt on purpose went past ±30° (test 3). Frederik: "It feels just
right."

The test image has no rain stick, because the flash is full. `orba` has 608 bytes free; chromatic mode as built
needs about 1.1 KB.

## Goal

1. Scale 8 of the daily firmware is a chromatic lead instrument: a major scale on the outer zone of the pads, the
   flats on the inner zone, one octave up or down by a tilt.
2. No feature goes for it: the rain stick stays.

## Users

| User | Wants |
| --- | --- |
| Frederik | to play major and minor melodies with every semitone, over three octaves, without a menu |

## User stories

1. I hold "A", tap pad 5 and tap pad 8 (yellow). I strike pads 4, 5, 3, 6, 2, 7, 1, 8 at the edge: a major scale
   from the root I picked, in its octave (root D3: D3 to D4). "A" plays the fifth below (A2).
2. I strike pads 3, 7 and 1 near the centre and the others at the edge: a natural minor scale.
3. I tilt the Orba toward me past about 25°. The ring flashes magenta, and the pads and "A" play one octave higher.
   I tilt it back: orange, the base octave. Away from me: blue, one octave lower.
4. I play a minor melody with the drums and the bass on. The bass plays the root, the 2, the 4 and the 5: it fits
   major and minor.
5. I pick scale 1 (Kurd). The pads play the handpan as before; a tilt does nothing.
6. On scale 1 I turn the Orba over. The rain stick plays, as before. On scale 8 a tilt only changes the octave: no
   rain (M4, test 1).

## Scope

### In scope

- Chromatic mode on scale 8, in `orba` and `play`, as tested in experiment PRD 0011.
- A byte hunt in `orba` for the room it needs.
- The log of the zone and the tilt in `play`.

### Out of scope

- A slide that bends a note (the concept's "sliding"), the expressivity mapping of the concept (filter, aftertouch,
  vibrato): experiment PRD 0011, Options considered.
- A band that follows the lead's third (experiment PRD 0011, open question 6).
- Louder high notes: the handpan voice gets quiet above about E5 (at root D5 the top note D6 peaks at −37.1 dBFS).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Scale 8 is chromatic in place of Phrygian. Its color stays yellow. A saved scale 8 opens as chromatic; the saved settings do not change. |
| F2 | Outer zone: the major scale (Ionian) from the root to its octave, in the zig-zag: pads 4, 5, 3, 6, 2, 7, 1, 8. The root is the root of pad 6 (D2..D5) in its octave: root D3 gives D3 E3 F♯3 G3 A3 B3 C♯4 D4. "A" plays the Ding a fourth below the root (A2), never below D2: then a fifth above the root (root D2: A2). The band and the drones take the root as their key, not the Ding (`handpan_key`). |
| F3 | Inner zone: a strike whose outer share is below 0.6 sounds one semitone lower. The outer share is the two outer sensors over the sum with the inner sensor, after the centre signal is taken off the inner sensor; from the frame that sets the strength. A ringing note keeps its pitch; the resonance of PRD 0016 follows the note that sounds. |
| F4 | Tilt octave: past +25° toward the player, the pads and "A" play one octave up; past −25° (away), one octave down; back to the base octave below ±20°. The tilt is low-passed (100 ms). Only with scale 8, in play mode (not in setup, not with a hand drum), and while the Orba is less than 70° from flat. A tilt that would put pad 4 below D2 or above D5 does nothing. A new octave applies to the next strike. It is never saved, and opening setup plays the base octave. |
| F5 | An octave change flashes the ring for 150 ms in the colors of the root gauge: blue lower, orange base, magenta higher. |
| F6 | The band on scale 8: the bass and its walk use the steps 1 2 4 5 (0, 2, 5, 7 semitones above the root). A note on beat 1 or 3 moves the bass root to the note that sounds (an inner F to F). The drones follow the root, as today; the tilt does not move the bass or the drones. |
| F7 | The rain stick stays in `orba` and `play`, on scales 1–7. On scale 8 it is off (M4, test 1: a tilt had two meanings): no grain runs, and they stay where they lie until another scale is picked. |
| F8 | The tilt test needs no atan2: it compares the low-passed gravity with the sines of 25°, 20° and 70°. It reads the rain stick's low-passed gravity (`rain.g`), no second filter. |
| F9 | Flash: `orba` keeps at least 256 bytes free (Frederik), and `play` fits. The byte hunt finds the room in existing code without a change a player can hear or see. If it does not reach it, Claude stops and asks Frederik. |
| F10 | The audio load in the busy case (band, ambience, room, fast playing) stays under 40 % (ADR 0007). |
| F11 | `play` logs as `probe_chromatic`: each touch with its zone and octave; the rain record every 250 ms also has the tilt and the octave. No record per octave change (flash; the rain record shows it). `orba` logs as before, without these fields. |
| F12 | Host checks: `render_chromatic` without `-DCHROMATIC` (notes, zones, the replay of test 1, tilt, angle); `render_handpan` with scale 8 chromatic in its table; `render_drums` walks on scale 8; all other host checks as on `main`. |
| F13 | Docs: PRD 0003 (Scales), `README.md` (Status), `docs/manual.md` (Scale: chromatic, the zones, the tilt; Gestures), `docs/development.md` (the new check), `spec/handpan/docs/architecture.md`, CLAUDE.md. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | the checks of F12 | they fail on `main` (no chromatic mode on scale 8) |
| M2 | F1–F8, F11–F13: chromatic mode without `-DCHROMATIC`, the tilt without atan2 | the host checks pass; `orba` and `play` build |
| M3 | F9: the byte hunt | `orba` at least 256 bytes free, `play` fits; the host checks give the same results |
| M4 | Frederik checks it on the Orba: test 1 with `play` (chromatic with the band, the rain stick, the busy case), then `orba` in daily use | how it feels; the load under 40 %; no octave change by accident |

## Progress

| M | Result |
| --- | --- |
| M1 | `render_handpan` has scale 8 chromatic in its table: "FAIL chromatic" on the code of `main`. `render_chromatic` without `-DCHROMATIC` does not link without chromatic mode (`handpan_flat`) |
| M2 | chromatic mode always in, no `-DCHROMATIC`, no `probe_chromatic`; the rain stick back. The tilt without atan2 reads `rain.g`. `render_chromatic`: all checks pass (the replay of test 1: 79 of 79). `render_handpan`: renders without scale 8 are bit for bit as on `main` (hash f17e5c17 on both); the stored hash is now efaebf6e. All 13 host checks pass; `render_drums`: scale 8 has 2 walks |
| M3 | with chromatic mode, `orba` was 100 bytes over, `play` 860. `rain.g` instead of a second filter: −72 bytes (`orba`). `-Oz`: no change. The per-strike handpan functions with `-Os`: −92 bytes, not taken (audio interrupt). `-flto` for COLD (ADR 0010): `orba` 48,576 bytes (**576 free**, F9: 256), `play` 49,132 (**20 free**). The zone rule in integers. LTO dropped `memcpy` before it emitted calls to it (`probe_pads` did not link): `memset`, `memcmp`, `memcpy` are now `used`. The vector tables of `orba` and `play` name the same handlers as on `main` |
| M4 | test 1, `play`, 109 s: scale 8 with the band, 126 strikes (20 inner), 32 octave changes, 6 rains (to the face and back). Touch to sound 4.1 ms on average, 6.1 ms at most; main loop 1.9 ms (as before LTO); no CapSense gap over 5 ms; audio load 31.1 % (no busy case: Frederik, "there is nothing to test really"); 4 settings saves, none failed. Frederik: "it felt good", but the rain stick should be off on scale 8 (two meanings for a tilt). Built: `rain.off` on scale 8 (F7), its check in `render_rainstick`; no pad-12 record (F11): `orba` 568 bytes free, `play` 32. All 13 host checks pass |
| M4 | `orba` with chromatic mode: "works". Frederik: chromatic notes "a tiny bit more quiet". Measured against Kurd (same strike, A-weighted, each pad alone): the attack equal (+0.3 dB), the ring after 1–2 s −2.2 dB (higher notes ring shorter), the motor pulse 15 % weaker (it falls with the distance above the Ding). Inner strikes are not weaker than outer ones (logs of tests 1–4). Changed (Frederik): pad 4 on the root in its octave, the Ding a fourth below (F2). Now: the attack −1.2 dB(A) (lower notes), the ring −0.2 dB, the motor pulse +4 %. The renders outside scale 8 bit for bit as on `main`; the stored hash is now be58e8c4. `orba` 524 bytes free, `play` 4. All 13 host checks pass. On the Orba (`orba`): Frederik, "That was it. I'm glad we found it" |

## Decision records

Taken with Frederik, in experiment PRD 0011:

- **Scale 8 in place of Phrygian, yellow.** Phrygian differs from Kurd and from Hijaz by one tonefield; no other
  scale moves.
- **The root of pad 6, not always C.**
- **Pad 4 on the root in its own octave, the Ding a fourth below** (after M4: was one octave above the
  Ding, D4–D5 at root D3). Frederik: switching scales should not feel like switching octaves. It also makes the
  notes ring longer and the motor pulse stronger (the "a tiny bit more quiet" of M4). Not taken: pad 4 on the fifth
  like the other scales (the root would leave pad 4), or the Ding one octave below the root (D1 at root D2).
- **Flats on the inner zone, not sharps** (a change to the concept): a minor scale is an inner strike on the same pad.
- **The tilt only on scale 8, and it moves the pads and "A".** Toward the player = up (test 2: "That is fine").
- **A neutral bass (1 2 4 5).** A fixed major or minor band would be wrong half of the time.
- **Hunt bytes first, keep the rain stick and the tilt** (after test 3).
- **256 bytes free in `orba` are enough** (F9).
- **No rain stick on scale 8** (after M4 test 1): a tilt had two meanings. Not taken: the rain stick only
  sideways on scale 8, or sideways on every scale.
- **No delay before an octave change**. A quick swing from toward to away passes the up octave for
  under 1 s (test 3, once, not noticed); a delay would make every change later and cost flash.

## Open questions

None.
