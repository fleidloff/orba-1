# PRD 0010: Tak for a knock from below

- Status: done, checked by Frederik on the Orba (tests 1 and 2)
- Owner: Frederik
- From: [experiment PRD 0003](../experiment-prds/0003-gu-boom-from-below.md) (the Gu boom, dropped: the speaker cannot
  play it)
- After: [PRD 0009](0009-pad-layout-without-play.md) and [PRD 0007](0007-handpan-sounds.md)
- Changes: the bump of [PRD 0003](0003-handpan-with-9-notes.md#bump-a-knock-on-the-body) (one sound for every knock)
- Touches: `firmware/shared/bump.c`, `firmware/shared/bump.h` (the knock direction), `firmware/handpan/handpan.c`, `firmware/handpan/handpan.h`
  (the tak voice), `firmware/handpan/play.c` (log, status), `tools/test_bump.c`, `tools/render_handpan.c`,
  [PRD 0003](0003-handpan-with-9-notes.md) (bump)

## Problem

Every knock on the body plays the same sound: the shell ring of PRD 0003. On a real handpan, players also tap the
bottom shell with the fingertips. That gives a short, dry, bright "tak", a different percussion sound.

Experiment PRD 0003 proposed a low "Gu" boom for a knock from below. The small Orba speaker does not play low
frequencies: PRD 0003 already found that it drops the D2 of the bass (73 Hz). A boom is mostly felt, so the speaker
would play only a weak, thin version of it.

## Goal

1. A knock from below plays a tak: short, dry and bright.
2. A knock on the side still plays the shell ring, as today.
3. When the direction is not clear, the Orba plays the shell ring. A wrong pick sounds like a variation, not like an
   error, because both sounds are shell sounds.

## Users

| User | Wants |
| --- | --- |
| Frederik | a second percussion sound without a menu, played like on a real handpan, that the speaker plays well |

## User stories

1. I hold the Orba in my left hand, pads up. I play notes with my right hand. With the fingertips of my left hand, I
   tap the bottom. I hear a short, bright tak, in time with my playing.
2. I knock on the side with my flat hand. I hear the shell ring and the Ding rings softly, as before.
3. I play a groove: notes on the pads, a tak from below on the off-beats, a side knock on beat 1.
4. The Orba lies on a table. I cannot reach the bottom. A knock on the side plays the shell ring, as before.

## Scope

### In scope

- The direction of a knock: from below or from the side.
- A tak voice next to the shell ring.
- A recording of real knocks from below and from the side, to set the direction rule.

### Out of scope

- The Gu boom (dropped, see [Problem](#problem)).
- More than two directions (for example a different sound for each side).
- A setting to turn the tak off.
- The chip's tap detector: it found fewer than half of the knocks (PRD 0002, M7).
- A change of the bump threshold, the touch guard or the gap between bumps. If M1 shows that taps from below are too
  soft for 1.5 g, that is a decision with Frederik.

## How it works

First guess. M1 sets the numbers from real knocks.

- **Direction:** the IMU axes are fixed to the body. Z is perpendicular to the pads, X and Y lie in the plane of the
  pads. So the direction does not depend on how you hold the Orba. The rest filter of `bump.c` already removes
  gravity.
- **Rule:** at the peak of the knock (the larger of the two samples that set the strength today), compare the change
  from rest on each axis. If |Z| is more than k times the larger of |X| and |Y|, the knock is from below: a tak. Else
  it is a side knock: the shell ring. First guess: k = 1.5.
- **The sign of Z is not used.** A knock from above lands on a pad or "A", and the touch guard drops it.
- **No extra delay:** the bump already waits for the sample after the crossing. The direction comes from the same two
  samples.
- **Sound:** 4 or 5 inharmonic modes from about 600 Hz to 5 kHz, each 6–25 ms, and a noise click of about 2 ms. No
  ringing notes (open question 3). The side shell has modes from 165 Hz to 2 kHz, 14–60 ms, and the Ding, the fifth
  and the octave ring softly.
- **Voice:** the tak uses the shell voice of `handpan.c` with a second mode table. A new knock restarts the voice, as
  today. The tak goes into the room, as the bump does.
- **Strength:** the peak sets the level, as for the bump.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | A knock along Z (by the rule of [How it works](#how-it-works)) plays the tak. Every other knock plays the shell ring of PRD 0003, unchanged. |
| F2 | The detection of PRD 0003 does not change: the threshold, the touch guard, the 80 ms gap, the strength and the time from knock to sound. A pad strike or the motor never plays a tak or a bump (PRD 0003, F15). |
| F3 | In M5, at least 18 of 20 taps from below (in the hand) play the tak, and at least 18 of 20 side knocks play the shell ring. |
| F4 | The tak is short, dry and bright: below −40 dB within 150 ms; brighter than the side shell; a hard tak louder than a soft one; it does not clip. It has no pitch, so it fits every scale and root. |
| F5 | The tak goes into the room, as the bump does. |
| F6 | `tools/test_bump.c` checks the direction with knock shapes from the M1 recording (from below, from the side, pad strikes) and fails when the rule breaks. |
| F7 | The status block counts the taks and the side bumps apart. The shake log keeps the axis and the sign of the peak. |
| F8 | The audio load with the busy case stays within 40 % ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). The firmware fits the 48 KB of code flash. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | Record: the shake log of `play` gets the change from rest on each axis at the peak. Frederik does 20 fingertip taps from below in the hand, 20 on the lap, 20 side knocks with the flat hand, 20 pad strikes | from the log: the value of k that splits from below and from the side; how many taps from below pass 1.5 g. If no k gets 18 of 20 right on both, the PRD stops (status "parked") **Done (test 1):** k = 1.5 stays; from below 2.4 to 1383, from the side 0.25 at most. In the hand 20 of 20 taps pass 1.5 g, on the lap 8 of 20 |
| M2 | F4: `tools/render_handpan` renders the tak (soft, medium, hard) next to the side shell, in `build/host/handpan/` | Frederik likes the tak on the Mac; the render checks of F4 pass **Done:** Frederik: "sounds right", dry |
| M3 | F1, F2, F6 as checks in `tools/test_bump.c`, with the M1 shapes | they fail on `main` **Done:** the M1 axes are in; the checks fail with k = 0.2 and k = 3.0, and on `main` (no direction) |
| M4 | F1–F8 in the firmware; PRD 0003 and the code comments updated | the project's checks pass; the firmware size **Done:** 9 host checks pass; 42,348 bytes of 48 KB |
| M5 | Frederik plays the user stories on the Orba, then the busy case of F8 with taps and knocks | by hand; F3 from the status counts; `isr_max_cycles` at most 115,200 (40 %). Test with `play.bin`, then flash `build/fw/orba.bin` back (the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) **Done (tests 1, 2):** the user stories by hand; F3 20 of 20 and 19 of 20; the busy case at 28.0 %, without a drone crossfade |

## Built

On branch `feat/prd-0010-tak`. k = 1.5, the first guess, stays after M1 (test 1).

- `firmware/shared/bump.c`, `bump.h`: `bump_sample` fills a `struct bump`: the change from rest on each axis, the largest of
  them, and `below` with a bump. At the peak (the larger of the two samples), |Z| above 1.5 times the larger of |X|
  and |Y| is a knock from below. The threshold, the touch guard, the 80 ms gap and the strength do not change (F2).
- `firmware/handpan/handpan.c`, `handpan.h`: `handpan_tak(strength)`. Two shells with the same voice: the side shell of
  PRD 0003 and the tak. Each knock restarts its own shell, so a tak over a ringing side shell does not cut it. The
  tak: modes at 640, 1170, 1930, 3080 and 4650 Hz, 25 to 6 ms; a 0.15 ms mallet pulse; a noise burst of 0.7 ms (time
  constant), low-passed at 7 kHz, into the modes and, at 0.1, straight to the out (the dry click). Gain 0.15. It stays
  dry: no ringing notes (open question 3, by ear in M2). It goes into the room as the bump does (F5). The side shell
  is unchanged: its render differs from `main` by at most −93 dB (float rounding).
- `firmware/handpan/play.c`: a tak plays `handpan_tak`, a side knock `handpan_bump`. `debug[7]` counts the side bumps,
  `debug[42]` the taks (F7). The shake log (pad 10) gets the change from rest on X, Y and Z at the peak (`inner`,
  `o_prev`, `o_next` in mg), their signs (`center` bits 0, 1, 2 set = negative) and the tak (`flags` bit 2, column
  `tak`). This is the M1 recording.
- `tools/render_handpan.c` (M2): `build/host/handpan/tak.wav` (tak soft, medium, hard, then a side knock, then a
  tak) and `tak_groove.wav` (user story 3: notes, a tak on the off-beats, a side knock on beat 1). Checks of F4: the
  tak is audible and does not clip (hard peak 0.46), harder is louder, below −40 dB within 150 ms, brighter than the
  side shell (slope energy 25 times), a tak over a ringing side shell does not clip.
- `tools/test_bump.c` (M3, F6), with the axes at the peak from test 1: 4 taps from below (in the hand, on the lap, in
  the groove; |Z| 2.4 to 7.8 times |X|, |Y|) play taks; 4 side knocks (the one that rocks Z most, 0.25, too) and a
  knock not clearly from below (|Z| 1.43 times |X|) play the shell ring; 20 pad strikes (Z down, X and Y up to 0.42)
  play nothing. It fails with k = 0.2 and k = 3.0.
- Size: `play.elf` 42,348 bytes of code (`main`: 41,712), of 48 KB.

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` (M1 recording, first tak) | M1, M2, F1, F3 | First listen on the Mac: `build/host/handpan/tak.wav`, `tak_groove.wav`. Then on USB, speaker, vibration off, no band. Wait 2 s between knocks, so each is one record. In this order: 20 fingertip taps from below with the Orba in the left hand, pads up; 20 taps from below with the Orba on the lap; 20 side knocks with the flat hand (in the hand); 20 pad strikes, soft and hard. Then play user story 3 for 30 s. End with both volume buttons, read the status | From `log_30.csv` (pad 10 rows): per group, the axes at the peak and how many passed 1.5 g; the k that splits from below and from the side (18 of 20 each, else the PRD is parked); `debug[7]` side bumps, `debug[42]` taks. Frederik: the tak on the Mac and on the Orba (level against the side shell; dry, or with a soft Ding). Then flash `build/fw/orba.bin` back **Done** (110 s, 26 touches, no band): no errors; `isr_max_cycles` 75,062 (26.1 %); `debug[42]` 44 taks, `debug[7]` 35 side bumps, `debug[8]` 7 dropped. The axes at the peak, \|Z\| over the larger of \|X\| and \|Y\|: **in the hand from below** 20 shakes at 1.59–4.71 g, ratio 4.9–1383, Z up: 20 taks. **On the lap from below** 20 shakes at 1.12–2.59 g, ratio 2.9–5.5: 8 taks, 12 under 1.5 g (silent). **Side knocks** 20 shakes at 1.16–2.75 g, ratio 0.01–0.25, mostly Y: 19 shell rings, 1 under 1.5 g. **Pad strikes** shakes up to 2.12 g, ratio 1.8–4.9, Z down: 7 dropped by the touch guard, the rest under 1.5 g, no sound. **Groove** (taks and side knocks, no notes): 16 taks and 16 shell rings, each right. So F3 passes (20 of 20, 19 of 20), and k = 1.5 lies in a wide gap (2.4 against 0.25). Frederik: the tak "sounds right"; it stays dry; the tak is for the hand only, the threshold stays 1.5 g |
| 2 | `play` (M5, user stories, busy case) | M5, F2, F8 | On USB, speaker. User story 3 with notes: notes on the pads, a tak from below on the off-beats, a side knock on beat 1, for 30 s. Then the busy case for a minute: drums 8, bass 8, start the band, room at 100 %, a drone, many notes and chords, with taks and side knocks between them. End with both volume buttons and read the status at once | `isr_max_cycles` at most 115,200 (40 %); `debug[19]` above 5 % (the band ran); `debug[21]` the handpan part; `debug[42]` taks and `debug[7]` side bumps; no tak or bump from a pad strike (each pad strike shake in the log has no strength). Frederik: the tak in the groove with the band. Then flash `build/fw/orba.bin` back **Done** (38 s, 57 touches): no errors; `isr_max_cycles` 80,576 (28.0 %). The slowest block per part: drums and bass 5.2 % (the band ran), ambience 2.2 % (the overtone drone, `debug[36]`, 3.7 % at most), handpan 11.3 % (11.9 % at most, with taks and knocks among the notes), room 8.4 %, limiter 0.8 %. 7 taks (Z up, ratio 3.6–61) and 11 side bumps (ratio 0.25 at most), each right. 14 shakes 0–6 ms after a touch (pad strikes, up to 2.4 g, Z down): 6 dropped by the touch guard, the rest under 1.5 g, none played a sound (F2). Not in this run: a drone crossfade, the worst case of PRD 0008 (36.7 %); a tak adds at most one shell of 5 modes to it, and it starts no notes. Frederik: the tak "fits the band" |

## Decision records

Taken by Claude, for Frederik's review:

- **M1 and a first M4 in one image.** The M1 log needs a firmware change anyway, and the tak costs about 600 bytes.
  So test 1 records the knocks and plays the tak with the first guess k = 1.5 at the same time. If M1 shows no k
  that splits the knocks, the PRD is parked and the branch is not merged, as the milestone says.
- **Two shells, not one with a second table.** With one shell, a tak right after a side knock would switch the
  modes while they ring, from high to low frequencies: the state then rings louder at the new frequency. Two
  shells ring over each other. The tak costs the same 5 modes as the side shell, and it starts no notes.

Taken with Frederik:

- **A tak, not a Gu boom.** The small speaker does not play low frequencies, so a boom would sound thin. The tak is
  bright, so the speaker plays it well. It is a real handpan sound: players tap the bottom shell with the fingertips.
- **A PRD, not an experiment.** The sound is clear. M1 checks the one open risk (the direction) before the firmware
  changes.

## Open questions

1. Are fingertip taps from below strong enough for the 1.5 g threshold? Handling goes up to 1.4 g. M1. **Answered
   (test 1):** in the hand, yes: 20 of 20 at 1.59–4.71 g.
2. Is the direction clear enough? A side knock can rock the body in the hand and move Z too. M1 sets k. **Answered
   (test 1):** yes. Side knocks rock Z by 0.25 of Y at most; taps from below have Z 2.4 times X and Y or more.
   k = 1.5 stays.
3. Does the tak make the Ding ring softly, as the side shell does, or does it stay dry? By ear in M2. **Answered
   (Frederik, test 1):** it stays dry.
4. Is a tap from below possible on the lap? If not, the tak is for playing in the hand only. M1. **Answered (Frederik,
   test 1):** the tak is for the hand. On the lap, 12 of 20 taps were 1.12–1.48 g, below the threshold; a lower
   threshold would let handling (up to 1.4–1.5 g) play taks. The threshold stays 1.5 g.
