# PRD 0011: Rain stick when you turn the Orba over

- Status: done, checked by Frederik on the Orba (test 1, then the 5 s rain on `orba.bin`)
- Owner: Frederik
- From: [experiment PRD 0005](../experiment-prds/0005-tilt-and-roll-gestures.md), option G2 (rain stick on roll),
  changed: a grain model and a turn up to upside down instead of a 30° roll
- Changed by: [PRD 0024](0024-rain-stick-follows-the-tilt.md) (the flow curve and the level of each grain follow
  the tilt: a slight tilt is a slow, quiet trickle)
- After: [PRD 0009](0009-pad-layout-without-play.md), [PRD 0007](0007-handpan-sounds.md) and
  [PRD 0010](0010-tak-from-below.md)
- Touches: `firmware/handpan/rainstick.c`, `firmware/handpan/rainstick.h` (new: the angle, the grains, the voice), `firmware/handpan/play.c`
  (IMU, mix, log, status), `firmware/handpan/Makefile`, `tools/render_rainstick.c` (new: WAVs and checks), `CLAUDE.md`
  (command), `spec/handpan/docs/architecture.md` (module table)

## Problem

The Orba senses how you hold it, but the firmware uses the IMU only for the knock on the body (the bump,
[PRD 0003](0003-handpan-with-9-notes.md)). A rain stick is a natural partner for a handpan, and you play it with
the same movement the Orba can sense: you turn it over.

Experiment PRD 0005 proposed a rain stick when you roll the Orba past 30°. While Frederik played, the roll went to
−86° and +69° ([hardware.md](../../hardware/hardware.md), IMU). So a 30° threshold would start the rain by accident.

## Goal

1. When I turn the Orba over, I hear a rain stick. It behaves like a real one: the grains run while it is turned,
   they run out after some seconds, and they run back when I turn it back.
2. A fast flip gives a full, dense burst. A slow turn gives a thin, long trickle.
3. Normal playing never starts the rain.
4. The rain stick is in front, as an instrument, but never louder than the handpan.

## Users

| User | Wants |
| --- | --- |
| Frederik | a rain stick without a menu, played with a real rain stick movement, that fits the handpan and the band |

## User stories

1. I play the handpan, pads up, on my lap or in my hand. No rain plays, also when I tilt the Orba while I play.
2. I turn the Orba over slowly. When it is past its side, a thin trickle starts. It gets denser as I turn further.
3. I hold it upside down and keep still. The rain runs on, gets thinner and ends after about 5 s.
4. I flip it over fast. I hear a full, dense burst that fades out in the same 5 s.
5. I turn it back. The grains run back and I hear the rain again.
6. I turn it back after half the rain. Only the grains that already fell run back, so the second rain is shorter.
7. I hold the Orba upside down and play a note on a pad. The note plays, as always, with the rain under it.
8. The band plays. I turn the Orba over. The rain fits in the mix with the drums. After a soft passage the rain is
   as loud as after a loud one.

## Scope

### In scope

- The angle of the Orba from gravity, in any direction.
- A grain model: the grains, where they lie, and how fast they run.
- A rain stick voice: grains that hit pins inside a tube.
- The level of the rain stick in the mix.
- A host tool that renders WAVs from angle paths and checks the model.

### Out of scope

- The other gestures of experiment PRD 0005 (G1 tilt filter, G3 band balance, G4 shake).
- The gyro. The grain model needs only the angle (see [Decision records](#decision-records)).
- A setting or a menu to turn the rain stick off.
- A rain stick that follows the tempo. The grains run free, as in a real rain stick.
- A change of the auto-off ([PRD 0004](0004-daily-use-power-and-lifecycle.md)): a turn is not a touch.
- A change of the pads, the bump or the band.

## How it works

First guess. M1 and M2 set the numbers.

### The angle

- The accelerometer measures gravity in body axes: Z is perpendicular to the pads, X and Y lie in their plane.
- The angle is the angle between body Z and "up": 0° flat with the pads up, 90° on its side, 180° upside down. The
  direction of the turn (roll, tilt forward) does not matter.
- A low-pass filter of about 100 ms removes the shake of the hands and the pad strikes. The bump keeps its own
  filter (`bump.c`, 0.5 s rest).
- During a fast flip the accelerometer also sees the movement, so the angle is not exact. The grain model smooths
  this out: the grains react to the angle over many updates, not to one sample.

### The grains

- The Orba is a closed box with grains in it. `s` is the share of the grains on the pad face (0..1). At power-on,
  the grains lie on the face that is down at that moment (no rain at power-on).
- **Above 110°**, the grains run to the pad face. **Below 70°**, they run back to the bottom face. **Between 70° and
  110°**, nothing runs: this gap is the friction of the grains, and it stops a wobble on the side from starting and
  stopping the rain.
- The flow (share a second) rises with the angle past the threshold: `flow = (0.3 + 0.7 · d) / 4 s`, with `d` from
  0 at the threshold to 1 at 180° (or at 0° on the way back). Upside down, all grains have fallen after about 5 s;
  near the threshold, after about 12 s. (8 s and 25 s before test 1, see [Decision records](#decision-records).)
- In the last 10 % the flow thins out (it scales with the share still to run), so the rain ends softly.
- The flow sets the grain rate: about 900 grains a second at full flow, few enough to hear single grains.

### The voice

- Dry, like dried chickpeas or rice in a wooden tube, not wet like water (Frederik, after the first WAVs).
- Frederik chose candidate B, "rice in wood", from four (A rice shaker, B rice in wood, C chickpeas, D sand).
- Each grain is a hard noise click (a time constant of 0.015–0.06 ms). Its level is a crackle: most grains are soft,
  a few are loud (0.05 + 0.95 · u³).
- The click excites one grain tick (2.5–8 kHz) and one low wooden knock (400–1,000 Hz, at most 0.4 of the level).
  Each grain retunes both from 64 random tunings, so no frequency stays: nothing sounds like a cavity or a bottle.
- Every tick and knock rings only about one cycle (to 1.5 cycles), so a grain is a click, not a drop of water.
  Nothing rings longer than 30 ms.
- The resonators are shared by all grains, so the load does not grow with the grain rate. The old rain sound
  (removed in PRD 0008) cost 12.6 ns a sample on the Mac; the rain stick should cost about the same.
- The rain stick goes into the room (reverb and echo), as the handpan does.

### The level

- The level of the rain stick is fixed. It does not follow how loud you played before (the band and the drones do,
  through `drums_follow`, down to −8 dB).
- At full flow, its peaks reach the peaks of the band at its full level, and its rms is clearly below a hard
  handpan note. The limiter (`audio.c`) stays as it is.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The firmware finds the angle from 0° (pads up) to 180° (upside down) from the accelerometer, in any direction of the turn, with a low-pass filter of about 100 ms. |
| F2 | The grain model of [The grains](#the-grains): the grains run to the pad face above 110°, back below 70°, not between; faster the further past the threshold; all grains fall in about 5 s at 180°; the flow thins out in the last 10 %. |
| F3 | Only the grains that fell run back: after a turn back at half the rain, the rain back is about half as long. At power-on, the grains lie on the face that is down, and no rain plays. |
| F4 | The rain stick voice of [The voice](#the-voice): dry (20 ms after the last grain, 40 dB down); its density and level follow the flow; it starts and ends without a click; it has no pitch, so it fits every scale and root; it goes into the room. |
| F5 | The level is fixed: it does not follow how loud you played before. At full flow, its peak is at most the peak of the band at 0 dB, its rms at most 15 dB under the band, and at least 3 dB below a hard handpan note (the rms of its first 0.5 s). First guess; Frederik sets it by ear in M2 and M5. (Changed by Claude twice, from "its peak at least 6 dB below the peak of a hard handpan note", see [Decision records](#decision-records).) |
| F6 | The rain stick is always on: in play, with the band on or off, with an ambience or a drone on, in the menus. There is no setting to turn it off. |
| F7 | Upside down, everything else works as always: the pads play notes, the bump plays, the buttons and the dial work. |
| F8 | Normal playing never starts the rain: in M5, 10 minutes of playing on the lap and in the hand start no rain. Turning the Orba over (10 slow turns, 10 fast flips) plays no bump. |
| F9 | `tools/render_rainstick.c` renders WAVs from angle paths (slow turn, fast flip, hold upside down, turn back halfway, wobble on the side, playing tilt from M1) into `build/host/rainstick/`, with a hard handpan note and a bar of the band for the level. Its checks fail when F2, F3, F4 or F5 break. |
| F10 | The status block counts the rains (to the pad face and back) and keeps the largest angle while no rain ran. The log keeps the angle a few times a second. |
| F11 | The audio load with the busy case (PRD 0003, test 18) plus a full rain stays within 40 % ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). The firmware fits the 48 KB of code flash. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | Record: the log of `play` gets the angle. Frederik plays 5 minutes on the lap and 5 in the hand, then turns the Orba over 10 times slowly and 10 times fast, and puts it down upside down on a table | from the log: the largest angle while playing (it must stay below 110° with a margin, else new thresholds); the shake peaks of the flips against the 1.5 g bump threshold |
| M2 | F4, F5, F9: `tools/render_rainstick` renders the angle paths | Frederik likes the sound and the level on the Mac; the checks of F9 pass |
| M3 | F2, F3, F5 as checks in `tools/render_rainstick.c` | they fail on `main` |
| M4 | F1–F11 in the firmware; `CLAUDE.md` and `architecture.md` updated | the project's checks pass; the firmware size |
| M5 | Frederik plays the user stories on the Orba, then the busy case of F11 with a full rain | by hand; F8 from the status counts; `isr_max_cycles` at most 115,200 (40 %). Test with `play.bin`, then flash `build/fw/orba.bin` back (the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) |

## Built

On branch `feat/prd-0011-rain-stick`, all by Claude while Frederik was away. M1 (the recording) and M4
(the firmware) are in one image, as in PRD 0010: test 1 records the angle and plays the rain stick with the first
guess at the same time.

- `firmware/handpan/rainstick.c`, `rainstick.h` (F1–F4): `rainstick_gravity(g)` with each accelerometer sample (416 Hz):
  a low-pass of 100 ms on the gravity vector, the angle from body Z (0–180°, any direction), the grain model of
  [The grains](#the-grains). `rain.s`, `rain.flow`, `rain.grains`, `rain.to_face`, `rain.back` for the log and the
  status. `rainstick_render` in the audio interrupt: a grain starts with an integer compare per sample (no float
  compare on the M7); each grain is a hard noise click (0.015–0.06 ms, crackle level 0.05 + 0.95 · u³) into one tick
  (2.5–8 kHz) and one wood (400–1,000 Hz, level up to 0.4) resonator, each retuned to one of 64 random tunings that
  ring about one cycle; plus the click itself, high-passed, at 0.6. 30 ms after the last grain the voice stops
  computing. Gain 0.40 (0.57 until Frederik set it by ear). Two voices before it sounded wet to Frederik: the first (modes of 5–80 ms, retuned) glided
  like bubbles, the second (fixed wood modes) sounded like a bottle that fills.
- `firmware/shared/audio.c`: the rain stick goes into the handpan bus, so it goes into the room (F4). Its cost is counted in
  the handpan part (`debug[21]`, `debug[26]`).
- `firmware/handpan/play.c` (F6, F7, F10): `read_imu` feeds every sample to the rain stick, in every mode. `debug[43]`:
  rains to the pad face (low 16 bits) and back (high 16 bits); `debug[44]`: the largest angle while all grains lie
  on the bottom face (0.1°). The log gets a pad 11 record every 250 ms: `first` the angle (0.1°), `second` the share
  on the pad face (× 1000), `peak` the grains a second.
- `firmware/shared/modal.h`: `m_sqrt` and `m_atan2_deg` (static inline). `imu.c` and `dial.c` use them: the atan2 was there
  twice already, the rain stick would have made it three times. `test_dial` and `test_controls` pass unchanged.
- `tools/render_rainstick.c` (M2, M3, F9): WAVs in `build/host/rainstick/`: `fast_flip`, `slow_turn`,
  `back_at_half`, `start_upside_down`, `wobble`, `playing`, `trickle_115` and `level` (the band, the fast flip at 1 s,
  a hard note at 3 s and 7 s). The playing path is synthetic (roll ±86°, pitch ±55°, 4 pad strikes a second at up to
  2.1 g) until test 1 records one. Checks, all pass:
  - F2: 90 % of a full face falls 3.66 s after the first grain, all of it at 4.98 s; at 95 % the flow is half the
    flow at 50 %; held at 105° or 75° for 38 s nothing runs; held at 115° or 65°, 90 % runs in 10.3 s; a wobble of
    72–108° and 60 s of the playing path start no rain.
  - F3: back over at 3 s with 42 % fallen: the rain back lasts 3.01 s, the first one 4.98 s (0.60); power-on upside
    down plays nothing, back over then plays a full rain.
  - F4: dry: 20 ms after the last grain, 145 dB under the full peak; held at 115°, −4.2 dB against the full flow; no
    pitch (the largest 20 Hz bin is 1.5 dB over the median of its third octave); the start jumps no more than the
    full rain; below −60 dB before the voice stops.
  - F5: the full rain peak 0.26 (the band 0.61), rms 0.0125, −12.5 dB against the band (drums 4, bass 4, rms
    0.053), −13.8 dB against a hard note on the lowest tonefield (rms of its first 0.5 s, 0.062). Gain 0.40.
  - 6–9 ns a sample on the Mac (the old rain sound: 12.6). No float compare (`vmrs`) in `rainstick_render`.
- Size: `play.elf` 44,800 bytes, `orba.elf` 44,816 bytes of code (`main`: 42,220), of 48 KB.

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` (M1 recording, first rain stick) | M1, M2, M5, F5–F8 | First listen on the Mac: `build/host/rainstick/fast_flip.wav`, `slow_turn.wav`, `back_at_half.wav`, `level.wav`. Then on USB, speaker, vibration off. **Run A** (under 10 minutes): 4 minutes of playing on the lap, 4 in the hand, pads up, as always; then 10 slow turns over and back, 10 fast flips over and back, and put it down upside down on the table. Play the user stories 2 to 7 on the way. End with both volume buttons and read the status. **Run B**: the busy case with a full rain: drums 8, bass 8, room 100 %, a drone, many notes and chords, flip it over during it and play upside down. End and read the status at once | Run A, from `log_30.csv` (pad 11 rows) and the status: the largest angle while playing (`debug[44]`, it must stay below 110° with a margin, else new thresholds); `debug[43]` rains, none while playing (F8); the shake peaks of the flips (pad 10 rows) against 1.5 g, `debug[7]` and `debug[42]` (no bump from a turn, F8). Run B: `isr_max_cycles` at most 115,200 (40 %); `debug[19]` above 5 % (the band ran); `debug[21]` the handpan part with the rain. Frederik: the sound, the length (8 s?), the level against the band and the handpan, with or without the room. Then flash `build/fw/orba.bin` back. **Result:** Frederik played his own run instead of Run A and B: 3 min 42 s, with and without the band, the rain stick over and over. Ended by the buttons; no fault, no restart, no audio error. 17 rains to the pad face, 15 back; up to 897 grains a second. `isr_max_cycles` 98,267 (34 %, under 115,200): F11 holds. `debug[7]` 0 bumps; `debug[42]` 15 taks, 11 of them in 5 s while upside down, one every 0.4–0.6 s, so probably knocks on the bottom face, not turns. `debug[44]` 109.9° does not show the playing angle: it is the angle just before each rain starts. No rain that Frederik did not want; F8 (10 minutes of playing only) was not run on its own. Frederik: "very nice"; sound and level perfect; the rain is too long at about 10 s, it must end after 5 s. Changed after the test: the length (see [Decision records](#decision-records)) |

## Risks

- A flip or putting the Orba down upside down shakes it above 1.5 g and plays a bump. M1 measures it.
- Fingers that hold the Orba upside down touch a pad and play a note. Frederik wants the pads on (F7), so this is
  a matter of how you hold it. M5 shows how often it happens.
- The Orba lies upside down on a table to rest. The rain plays once and stops, because the grains run out.

## Decision records

Taken by Claude, for Frederik's review:

- **F5 in rms, not in peaks.** The band's drums peak at 0.54, a hard handpan note at 0.13–0.34, so the band itself
  is far over the old rule. A rain is noise: its peak is 6.7 times its rms. With a peak 6 dB under a hard note, the
  rain would be 14 dB under the band; with an rms near the band, its peak is over the note. Loudness is closer to
  the rms, so F5 compared rms: 2.6 dB under the band, 4 dB under a hard note.
- **F5 again: the band's peak caps the rain.** The dry voice crackles: its peak is 21 times its rms. At the rms of
  the band it would peak at 1.1, over the limiter (0.95), and the limiter would duck the whole mix on loud grains.
  So the peak at full flow may reach the band's peak (0.61), and the rms must stay within 9 dB of the band, so the
  rain is not lost. That gave a peak of 0.54, rms −6.2 dB.
- **The rain ends.** "The flow scales with the share still to run" alone never ends: the last grains would trickle
  for ever. The flow stops falling at 10 % of its value, so the face empties: 3.6 s at the full flow, then 1.3 s
  thinner. 5 s in all, upside down (9.9 s before test 1).
- **Resonators that keep their amplitude when retuned.** Each grain retunes one tick resonator to a random tuning. A
  plain two-pole resonator rings louder when it moves to a lower frequency (the lesson of the two shells, PRD 0010);
  the rotated form (a turning vector that shrinks) keeps its amplitude. Since the dry voice, the wood resonators are
  retuned per grain too: fixed modes, excited all the time, sounded like a bottle that fills.
- **M1 and M4 in one image.** Frederik tests only the final result, so test 1 records the playing angle and plays
  the first guess. If the playing angle comes near 110°, the thresholds change before M5 counts.
- **No free status slot for the cost.** The rain stick counts with the handpan part (`debug[21]`, `debug[26]`).

Taken with Frederik:

- **Dry, not wet.** The first WAVs sounded like water. It must sound like dried chickpeas or rice in a wooden tube:
  hard clicks, short grain ticks, a damped wooden body, nothing that glides or rings. The second WAVs still
  sounded like "filling a bottle with water from the tap". From four candidates, Frederik chose B, rice in wood.
- **3 dB quieter.** In `level.wav` the rain was "a bit" too loud for Frederik. The gain went down 3 dB: peak 0.39,
  rms −9.1 dB against the band. The lower limit of F5 went from 9 to 12 dB under the band, so his level passes.
  Test 1 checks it on the Orba: "volume and sound were perfect".
- **5 s, not 10 s.** After test 1, Frederik wanted half the grains: upside down, all of them on the other face
  after 5 s. A full face now empties in 4 s instead of 8 s (`EMPTY_S`); the grains a second stay the same, so the
  rain sounds as dense and as loud as in test 1, only shorter. A turn near the threshold now runs about 12 s.
  Frederik on `orba.bin`: "5 s is perfect".
- **3 dB quieter again.** Frederik set the gain from 0.57 to 0.40 by ear: peak
  0.26, rms −12.5 dB against the band. The lower limit of F5 went from 12 to 15 dB under the band, so his level
  passes.

- **A turn up to upside down, not a 30° roll.** While Frederik played, the roll went to −86°. A threshold past the
  side (110°) is a movement you only make on purpose.
- **A grain model, not "rotation speed sets the level".** A real rain stick sounds from gravity, not from the speed
  of the turn. Its best part is the trickle while you hold it still, and a speed mapping would stop the sound when
  the turn stops. With the grain model, the speed still counts: a fast flip gives a full burst, a slow turn a
  thin trickle.
- **No gyro.** The grain model needs only the angle. The gyro measures speed, which the model does not use.
- **Upside down, the pads still play.** You can play the Orba upside down.
- **Always on.** No setting and no menu entry.
- **In front, not an add-on, but never louder than the handpan.** It fits in the mix with the drums. Its level does
  not follow how loud you played before.
- **The speaker does not get in the way.** The speaker is on the bottom, so it faces up when the Orba is upside down.
- **The grains run free.** They do not follow the tempo (open question 3 of experiment PRD 0005).

## Open questions

1. Are 70° and 110° right? M1 measures the largest angle while playing.
2. ~~Is 8 s at 180° the right length?~~ No: 5 s, by Frederik in test 1.
3. Does the rain stick sound better with or without the room? By ear in M2.
