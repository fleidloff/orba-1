# PRD 0019: The soft pad as loud as the other drones

- Status: done, checked by Frederik on the Orba ("perfect"), on `feat/prd-0019-soft-pad`
- Owner: Frederik
- Changes: [PRD 0008](0008-drones.md) (the soft pad on pad 3 of the ambience menu, and the level check of the drones)
- Touches: `firmware/handpan/ambience.c` (`balance`, the soft pad's partial levels in `start` and `drone_control`),
  `tools/render_ambience.c` (the level check), `spec/handpan/prds/0008-drones.md`

## Problem

Frederik: the third drone (pad 3, then pad 3 in the ambience menu) is barely noticeable, also in good headphones.

Nothing changed. The soft pad sounds the same since PRD 0008. The only later change to
`firmware/handpan/ambience.c` is the `NOT_PER_SAMPLE` attribute (`6ea1edf`), which does not change the sound.

The cause is how PRD 0008 set the levels. `balance` gives the 4 drones the same rms (about 0.022). The ear does not
hear rms. It hears low tones much more weakly than mid tones at the same rms. The soft pad is only sines on the root,
the fifth and the octave (D2 = 73 Hz to A3 = 220 Hz on D). The other drones are saws and pulses with many harmonics.

Measured on `build/host/ambience/` (from 5 s on, A-weighted):

| Drone | rms | A-weighted | Above 250 Hz |
| --- | --- | --- | --- |
| Tanpura | −33.8 dBFS | −40.8 dB(A)FS | 34 % |
| Shruti box | −33.1 dBFS | −42.5 dB(A)FS | 19 % |
| **Soft pad** | −33.2 dBFS | **−50.5 dB(A)FS** | **1 %** |
| Overtone | −33.3 dBFS | −43.0 dB(A)FS | 29 % |
| Soft pad, soft playing | −41.8 dBFS | −61.2 dB(A)FS | 0 % |

So the soft pad is 8–10 dB quieter by ear than the other drones. On the speaker it is almost silent: the speaker
plays very little below 250 Hz.

## Goal

1. The soft pad is as loud as the other 3 drones, in headphones and on the speaker. It stays smooth and very calm.

## Users

| User | Wants |
| --- | --- |
| Frederik | to hear the soft pad under the handpan as well as the other drones |

## User stories

1. I put on headphones. I open the ambience menu (hold "A", tap pad 3) and tap pad 1, then pads 2, 3 and 4. All 4
   drones are about equally loud. The soft pad is still the smoothest.
2. The same on the speaker. I hear the soft pad, also if it is less full than in headphones.
3. I play softly for 20 s with the soft pad. It gets quieter and darker, as the other drones do.

## Scope

### In scope

- The level and the partial mix of the soft pad.
- A level check in `tools/render_ambience.c` that hears like the ear, so a dark drone cannot pass again.

### Out of scope

- The other 3 drones and the 4 natural sounds: their levels stay.
- New oscillators or a new waveform for the soft pad. The soft pad is already the most expensive drone (10.2 % in
  PRD 0008 test 3), and `orba` has 1,268 bytes of flash free.
- Low notes on the speaker in general ([experiment PRD 0009](../experiment-prds/0009-low-notes-on-the-speaker.md)).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | At full level, the soft pad's A-weighted level is within 2 dB of the mean of the other 3 drones, on D and on C#. |
| F2 | The soft pad stays sines on root, fifth and octave, each with its detuned twin (PRD 0008). Only the levels of its 8 sines and its `balance` change. No new code per sample. |
| F3 | The soft pad's octave, twelfth and double octave get more weight against the root, so more of it is above 250 Hz (paper estimate: about +3 to +5 dB A-weighted at the same rms). `balance` closes the rest of the gap. |
| F4 | Soft playing stays as in PRD 0008 F4: about −8 dB and darker. |
| F5 | The peak stays at most 0.15 (the check of PRD 0008). |
| F6 | `tools/render_ambience.c` checks the drone level A-weighted: F1, and each drone within 3 dB of the mean of the 4 (the overtone drone is 2.5 dB low on C# since PRD 0008, out of scope). The rms window 0.015 to 0.03 goes (a brighter drone can be quieter by rms, a darker one louder). |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F6 as failing checks in `tools/render_ambience.c` | they fail on `main` **Done:** on `main` the soft pad is 9.0 dB (on D) and 4.7 dB (on C#) below the other 3; the farthest drone 6.8 dB from the mean |
| M2 | F1–F5: the brighter soft pad (A, Frederik's pick) | all render checks pass **Done,** see [Built](#built) |
| M3 | Frederik plays the user stories on the Orba with `orba`, in headphones and on the speaker | by hand; the full host checks and `make -C firmware/handpan` pass. The way back is the `orba` before this PRD, then stock 0.15.13 ([hardware.md](../../hardware/hardware.md#development-loop)). See [Test session](#test-session) **Done:** Frederik: "perfect" |

## Built

- `firmware/handpan/ambience.c`, the soft pad:
  - the root and the fifth 0.6 (were 1 and 0.7), their twins 0.3 (were 0.5 and 0.35);
  - the octave 0.8, its twin 0.4, also when you play soft (were 0.4 and 0.2, times the brightness);
  - the twelfth 0.6 and the double octave 0.5, times the brightness 0.25..1 (were 0.25 and 0.15, times the
    hardness 0..1, so gone when you play soft);
  - `balance` 0.118 (was 0.096): rms 0.028, peak 0.089.
  - No new code per sample; `drone_control` sets 2 levels, not 4. `orba`: 1,280 bytes of flash free (12 more).
- `tools/render_ambience.c`: an A-weighting filter (IEC 61672, 0 dB at 1 kHz) and the checks of F1 and F6. The peak
  check of the drones stays; the rms window goes.
- Measured (dB(A)FS, from 5 s on):

| Drone | On D | On C# | Soft playing, on D |
| --- | --- | --- | --- |
| Tanpura | −40.3 | −37.8 | −50.4 |
| Shruti box | −42.4 | −39.5 | −51.9 |
| **Soft pad** (was) | **−43.8** (−51.2) | **−38.1** (−44.4) | **−56.1** (−62.5) |
| Overtone | −44.0 | −41.8 | −53.5 |

- The soft pad against the mean of the other 3: −1.6 dB on D, +1.6 dB on C# (F1). Soft against hard: −9.2 dB by rms,
  brightness 0.76 (F4). Soft playing, it is still about 4 dB below the others by ear: it gets darker than they do.
- All host checks and `make -C firmware/handpan` pass.
- To listen to: `build/host/ambience/3_pad.wav` (on D), `3_pad_csharp.wav`, `3_pad_soft.wav`, and the other drones
  next to it (`1_tanpura.wav`, `2_shruti.wav`, `4_overtone.wav`).

## Test session

| Test | Image | What | Frederik does | Expected |
| --- | --- | --- | --- | --- |
| 1 | `orba` (M3) | F1–F4, user stories 1–3 | First listen to the WAVs on the Mac in headphones. Then flash `build/fw/orba.bin`. In headphones: hold "A", tap pad 3, tap pads 1, 2, 3, 4, about 10 s each; the root on D, then on C#. The same on the speaker. Then the soft pad for 20 s with soft playing, then hard | all 4 drones about equally loud; the soft pad smooth and calm, heard on the speaker; soft playing quieter and darker **Done.** Frederik: "perfect" |

## Decision records

Taken with Frederik:

- **A: the brighter soft pad.** More weight on the octave, the twelfth and the double octave, then `balance`. Not
  B (only louder): it adds about 8 dB of low energy under the bass and stays almost silent on the speaker.

Found, for Frederik's review:

- **Nothing changed: the soft pad was always this quiet.** PRD 0008 set the drones to the same rms, and the soft pad
  passed the rms check.

## Open questions

1. ~~Soft playing, the soft pad is still about 4 dB below the other drones by ear.~~ It stays (Frederik, test 1:
   "perfect").
