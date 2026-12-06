# PRD 0024: The rain stick follows the tilt

- Status: done, checked by Frederik on the Orba (test 2: "perfect"), on `feat/prd-0024-rain-stick-tilt`
- Owner: Frederik
- Changes: [PRD 0011](0011-rain-stick.md) (The grains: the thresholds and the flow curve; The voice: the level of each
  grain; F2, F4 and F8)
- Touches: `firmware/handpan/rainstick.c` and `rainstick.h` (the thresholds, the flow curve, the level of each grain),
  `firmware/handpan/play.c` (`debug[44]` removed for flash), `tools/render_rainstick.c` (checks and new WAVs),
  `docs/manual.md` (the rain stick row and the threshold), `spec/handpan/prds/0011-rain-stick.md` (a pointer to this PRD)

## Problem

Frederik played with bottles of rice and dried beans. With the bottle tilted only a little, fewer beans
moved, and the sound was much quieter. Tilted more, or upside down, more beans moved and the sound was loud.

The rain stick of PRD 0011 already follows the angle, but the range is too small to hear:

- Just past the threshold (110°), the flow is 30 % of the flow upside down. Held at 115°, the rain lasts about 14 s,
  upside down 5 s.
- Each grain hits at the same level at every angle. Only the number of grains changes. So 115° is only 4.6 dB quieter
  than upside down, and 135° only 2.6 dB.
- The rain starts only at 110°, 20° past the side. A bottle starts to pour just past the side (Frederik, test 1).

## Goal

1. A slight tilt past the side gives a slow, quiet trickle that runs for a long time, as with a bottle tilted a
   little.
2. The further I turn the Orba, the faster and louder the grains run. Upside down stays as today: a full rain of 5 s.
3. I can pour in steps: a trickle first, then more tilt for a swell. Grains are left for the swell, because the
   trickle runs slowly.
4. The grains start to run just past the side, not 20° later.

## Users

| User | Wants |
| --- | --- |
| Frederik | a rain stick that he controls with the tilt, like a bottle of beans: quiet and long at a slight tilt, loud upside down |

## User stories

1. I turn the Orba just past its side (about 100°) and hold it. A thin, quiet trickle runs for about 25 s.
2. I hold it at about 135°. The rain is clearly louder and denser and runs for about 11 s.
3. I flip it upside down fast. I hear the full, dense rain of today, and it ends after 5 s.
4. I hold it at 100° for some seconds, then turn it further to 130°, then upside down. The rain swells at each step,
   and grains are still left for the last one.
5. I turn it back a little past the side (below 85°). The grains run back slowly and quietly, as in story 1.
6. I play with the band and hold a slight tilt. The trickle is quiet under the band; it is for quiet moments.
7. I play pads up, as always, on the lap and in the hand. No rain starts.

## Scope

### In scope

- The thresholds: where the grains start to run.
- The flow curve: how fast the grains run at each angle.
- The level of each grain at each angle.
- The checks and WAVs of `tools/render_rainstick.c`.
- The manual.

### Out of scope

- The angle filter, the voice (rice in wood), the level upside down (F5 of PRD 0011).
- The grains a second upside down (900) and the 5 s upside down.
- The rain stick on scale 8 (it stays off, PRD 0023).
- A grain model where a slight tilt moves only part of the grains (an angle of repose). Frederik chose the long
  trickle over it (see [Decision records](#decision-records)).

## How it works

- **The thresholds:** above 95°, the grains run to the pad face; below 85°, they run back (110° and 70° before).
  Between 85° and 95° nothing runs: a gap of 10° for the friction of the grains, so a wobble on the side does not
  start the rain.
- `d` is how far past the threshold the Orba is: 0 at 95°, 1 at 180° (on the way back: 0 at 85°, 1 at 0°).
- **The flow**, as a share of the flow upside down: `0.16 + 0.84 · d²` (before `0.3 + 0.7 · d`). The grain rate
  follows the flow, as before. The square keeps the flow thin over the first third and gives the most change near
  180°.
- **The level of each grain** (its amplitude): `0.4 + 0.6 · d` (before 1). At a slight tilt a grain rolls a short
  way and hits softly; upside down it falls the full length.
- The level follows the angle while the grains run, so a turn during a rain swells or thins it at once. The tail (the
  last 10 %) stays as it is.

From `render_rainstick` (100° and 135° measured, 115° from the formulas):

| Angle | 90 % of the grains run in | Level against upside down |
| --- | --- | --- |
| 100° | 22 s | −15.5 dB |
| 115° | about 17.5 s | about −12 dB |
| 135° | about 10.5 s | −7.6 dB |
| 180° | 3.7 s (all in 5 s) | 0 dB |

In the mix, a trickle at 100° is about 28 dB under the band (upside down: 12.4 dB under the band, PRD 0011 F5).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The grains run to the pad face above 95°, back below 85°, not between. The flow is `0.16 + 0.84 · d²` of the flow upside down, in both directions. 5° past a threshold, 90 % of a full face runs in 20–25 s; upside down, all of it in about 5 s, as before. |
| F2 | The level of each grain is `0.4 + 0.6 · d`, set from the current angle. Held at 100°, the rain is 13–17 dB under the full flow (rms); at 135°, 6–10 dB under. |
| F3 | Upside down nothing changes: the full rain has the same rms and peak as before (within 1 dB), so F5 of PRD 0011 holds. |
| F4 | The pour (100° for 7 s, 130° for 4 s, then upside down) still has grains when it reaches upside down, and the rain gets louder at each step. |
| F5 | The checks of PRD 0011 that do not change still pass: no rain while playing (the synthetic playing path) or on a wobble inside the gap (90 ± 4°), run back, power-on, dry, no pitch, no click at the start, scale 8 off. |
| F6 | `tools/render_rainstick.c` checks F1–F4 and renders `hold_100`, `hold_135` and `pour` into `build/host/rainstick/`. The checks fail on `main`. |
| F7 | `docs/manual.md`: a slight tilt gives a slow, quiet trickle and upside down a full rain of 5 s; the rain starts at about 95°. |
| F8 | `orba` and `play` fit the 48 KB of code flash. The audio load does not grow (fewer grains at a slight tilt, the same cost a sample). |
| F9 | Normal playing pads up starts no rain: in test 2, 3 minutes of playing on the lap and in the hand stay below 95° (from the log). |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F6: the checks of F1–F4 in `tools/render_rainstick.c` | they fail on `main` |
| M2 | F1–F5 in `firmware/handpan/rainstick.c`, F7 | the project's checks pass; the size of `orba` and `play` (F8) |
| M3 | Frederik listens to `hold_100.wav`, `hold_135.wav`, `pour.wav` on the Mac | by ear: the curve and the level of a slight tilt |
| M4 | Frederik plays the user stories on the Orba, with and without the band; F9 | by hand. Test with `play.bin`, read the status, then flash `build/fw/orba.bin` back (the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) |

## Built

On branch `feat/prd-0024-rain-stick-tilt`, by Claude.

- M1: `tools/render_rainstick.c` checks F1, F2 and F4 (and F3: upside down as before, rms 0.0125, peak 0.26). On
  `main`, F1, F2 and F4 fail: 90 % runs in 10.3 s at 115°; 115° is −4.1 dB, 135° −2.8 dB; the pour has no grains
  left at 13 s. The old check "5 degrees past the threshold, 10.3 s to 90 %" became F1. `trickle_115.wav` became
  `hold_100.wav`; new: `hold_135.wav`, `pour.wav`.
- M2: `firmware/handpan/rainstick.c`: `SLOW` 0.3 → 0.16, the flow rises with `d²`; `HIT_SLOW` 0.4, `rain.hit = 0.4 + 0.6 · d`
  scales the click of each grain. `rain.hit` is a field of `struct rain` (8 bytes less than a separate volatile).
- After test 1: `OVER` 110° → 95°, `BACK` 70° → 85°. The checks follow: the holds at 92°, 100°, 88°, 80° (were 105°,
  115°, 75°, 65°); the wobble 90 ± 4° (was ± 18°, which now crosses both thresholds); the pour 100° → 130° (with 115°
  → 140° only 20 % of the grains were left at 13 s, so the last step was hardly louder).
- The checks of `render_rainstick`, all pass:
  - F1: nothing runs at 92° or 88°; 5° past 95° or below 85°, 90 % runs in 22.1 s; upside down 90 % in 3.72 s, all
    in 5.04 s.
  - F2: held at 100°, −15.5 dB; at 135°, −7.6 dB against the full flow.
  - F3: upside down rms 0.0126, peak 0.264 (as before); F5 of PRD 0011 holds (−12.4 dB under the band).
  - F4: the pour at 100° −14.6 dB, at 130° −9.4 dB, upside down +0.1 dB; 38 % of the grains left at 13 s.
  - F5: all other checks of PRD 0011 pass, also the synthetic playing path (roll ± 86°, pitch ± 55°, pad strikes);
    5.4 ns a sample on the Mac (5.9 before).
- F8, flash: the change costs 40 bytes (gravity +28, render +12). `play` was then 36 bytes over. `debug[44]` (the
  largest angle while no rain ran) went: test 1 of PRD 0011 showed it gives only the angle just before each rain,
  so no test reads it. Now `orba` has 472 bytes free (524 before), `play` 16 (4 before). The new thresholds cost
  nothing.
- F7: the rain stick row and the threshold in `docs/manual.md`. PRD 0011 points to this PRD.
- The 13 host checks of `CLAUDE.md` pass. `render_sample` was not run: it does not use the rain stick, and it
  rewrites `docs/orba-sample.m4a`.

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` (110° / 70°) | M3, M4, open questions 1 and 2 | First listen on the Mac: `build/host/rainstick/hold_115.wav`, `hold_135.wav`, `pour.wav`, `level.wav`. Then on USB, speaker, vibration off: hold the Orba just past its side until the rain ends; then at about 135°; then the pour (a slight tilt, more, upside down); a fast flip; turn back a little below the side. Then the same with the band on (drums 4, bass 4). End with both volume buttons, run `read_status.py`, then flash `build/fw/orba.bin` back | the status: `debug[43]` rains, no fault; Frederik: the level and the length at a slight tilt, with and without the band. **Result:** 99 s, ended by the buttons; no fault, no restart, no audio error; `isr_max_cycles` 45,110 (15.7 %). 9 rains to the pad face, 9 back; from the log, 9 turns from 117° to 180°, each held 1.5–5.5 s, up to 890 grains a second. No pad played (`pads_seen` 0) and the band did not run (`debug[19]` 683 cycles), so the band part and the busy case are not covered. Frederik: "it's nice, but I think the flowing should already start when above 90 degrees". He chose 95° / 85° (a 10° gap) over 90° / 90° and 100° / 80° |
| 2 | `play` (95° / 85°) | M4, F9, open questions 1 and 2 | First 3 minutes of normal playing only, pads up, on the lap and in the hand, no turn on purpose (F9). Then on USB, speaker: hold the Orba just past its side (about 100°) until the rain ends; then about 135°; the pour (slight tilt, more, upside down); a fast flip; turn back a little below the side. Then the band on (drums 4, bass 4), play notes and do the pour again. End with both volume buttons, run `read_status.py` before you flash `build/fw/orba.bin` back | from the log: the largest angle in the first 3 minutes (below 95°, F9), the rains and their angles; the status: no fault, `debug[19]` above 5 % (the band ran), `isr_max_cycles` at most 115,200 (40 %). Frederik: the start just past the side, the level and the length of a slight tilt, with the band. **Result:** Frederik ran a short version: 108 s, ended by the buttons; no fault, no restart, no audio error. `isr_max_cycles` 86,681 (30.1 %, under 115,200); `debug[19]` 19,757 (6.9 %: the band ran); all 9 pads played. 69 s of playing before the first turn: the largest angle 78.9°, no grain (F9 holds for 69 s, not the 3 minutes). Then 3 rains each way (`debug[43]`), turns to 172° and 169°, up to 766 grains a second. Frederik: "I think it's perfect. If it gets triggered by accident, then it's very quiet" |

## Risks

- **Flash.** `play` had 4 bytes free, `orba` 524 (after PRD 0023). M2 freed the bytes in `play` (see [Built](#built)):
  now 16 and 472.
- **Rain while playing.** While Frederik played, the roll reached 86° ([hardware.md](../../hardware/hardware.md), IMU). The
  threshold is now 95°, a margin of 9° (24° before). A false start at 96° is very quiet (about −16 dB) and slow, but
  it can happen. Test 2 measures the playing angle (F9).
- **Lost under the band.** At 100° the trickle is about 28 dB under the band. With drums it may be almost gone. If
  Frederik wants it audible over the band, the curve gets less steep.
- **A long trickle by accident.** Held just past 95°, the rain runs about 25 s.

## Decision records

Taken with Frederik:

- **A long, quiet trickle (option 1).** At a slight tilt all grains still run, only slowly: about 25 s just past the
  threshold. Frederik chose it from the WAVs over option 3 (the same length as before, only quieter: in the pour, the
  grains are gone before the swell) and over an angle of repose (a slight tilt moves only part of the grains, then
  stops).
- **Two effects, not one.** Fewer grains and softer grains at a slight tilt, as in a bottle: fewer beans move, and
  they fall a shorter way. Fewer grains alone would need a flow of about 3 % for −15 dB, and the rain would run for
  minutes.
- **95° / 85°, not 110° / 70° (after test 1).** The rain must start just past the side, as a bottle pours. A gap of
  10° stays, so a wobble on the side does not start and stop the rain, and the margin over the playing roll (86°) is
  9°. 90° / 90° (no gap) and 100° / 80° were the other choices.
- **The curve starts at the new threshold.** `d` runs from 95° to 180°, so 100° now sounds as 115° did before the
  change of the thresholds (−15 dB), and 115° is louder (about −12 dB).

Taken by Claude, for Frederik's review:

- **The same curve on the way back.** A slight tilt back below 85° gives the same slow, quiet trickle. The model was
  symmetric before, and a bottle is too.
- **Upside down as before.** The flow, the grains a second and the level at 180° do not change, so F5 of PRD 0011
  and Frederik's "5 s is perfect" still hold.
- **The pour and the wobble of the checks follow the thresholds.** The pour starts at 100° (a slight tilt now), the
  wobble stays inside the gap (90 ± 4°).

## Open questions

1. ~~Is −15 dB just past the side right, or too quiet under the band?~~ Right: "perfect" (test 2).
2. ~~Is 25 s just past the side right, or too long?~~ Right: "perfect" (test 2).
3. ~~Does normal playing stay below 95°?~~ In test 2 it stayed below 79° for 69 s; an accidental start is very quiet
   (Frederik).
