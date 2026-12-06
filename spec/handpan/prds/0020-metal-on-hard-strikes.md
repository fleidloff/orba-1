# PRD 0020: Metal on hard strikes: a contact tick (A), or a sparkle of the note (B)

- Status: done, checked by Frederik on the Orba ("superb", "very subtle"), on
  `feat/prd-0020-metal-on-hard-strikes`: candidate A, the handpan and the steel pan only, 19 dB under the note.
  Candidate B (M1b) was not needed
- Owner: Frederik
- Changes: [PRD 0016](0016-livelier-handpan.md) (a hard strike gets a sound of its own, next to the glide)
- Touches: `firmware/handpan/handpan.c` (A: a third `shell_def` and `shells[2]`, started in `handpan_render` at a hard
  strike; B: a small pool of sparkle voices), `tools/render_handpan.c` (new WAVs, new checks, the FNV hash of sound 1
  if its render has hard strikes)

## Problem

A hard strike and a medium strike differ in level, mallet width and glide (PRD 0003, PRD 0016). The glide gives
the pitch a "ping" (Frederik: "phenomenal"). The timbre has no "ping": the mallet pulse only excites the 3 partials
of the note, and they are the same partials at each strength.

On a real handpan, a hard strike also gives a short bright sound of the hand on the steel, and high modes of the
tonefield that fade in a few tens of ms. The Orba has nothing that is only in a hard strike.

## Goal

1. A hard strike has a short, bright, metallic edge. A soft or medium strike sounds as today.
2. The edge is subtle: it makes a hard strike more vivid, it never sounds like a clang, a click from a fault, or a
   second instrument.

## Users

| User | Wants |
| --- | --- |
| Frederik | hard strikes that sound and feel like steel, with no change to how he plays |

## User stories

1. I strike the Ding hard. I hear a short bright "tick" of metal at the start, then the note as before.
2. I tap the same pad softly and medium. It sounds as today: no tick.
3. I play a hard chord with "A". I hear one tick, not a rattle.
4. I play the busy case (drums 8, bass 8, a drone, room 100 %, chords, many hard strikes). Nothing distorts and
   nothing stops.

## Candidates

We build A first. B comes only if Frederik does not like A (Frederik).

- **A: a contact tick.** A short burst of high, inharmonic modes and a little noise, the same for each note: the hand
  on the steel. It reuses the shell of the side knock and the tak (`shell_def`, `shell_render` in `handpan.c`), as a
  third shell. Cheap in flash, RAM and load.
- **B: a sparkle of the note.** 3 high modes of the struck note (inharmonic ratios above its 3 partials, about 5 to
  10 × f), 30–80 ms long, only on hard strikes. It follows the note, so it sounds more like "the note shines" than
  like a contact. A voice has at most 3 partials ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)), so B
  needs its own small pool of voices: more flash, RAM and load than A.

## Scope

### In scope

- A sound that only hard strikes on the pads and on "A" make, for the 5 handpan sounds.
- Its values, set by ear in M1: the strength from which it starts, its level, its modes.

### Out of scope

- A dial or a menu for it. It is always on, with fixed values (as the glide and the resonance of PRD 0016).
- The bass, the hand drums, the drones, the rain stick: other instruments. The bass uses `handpan_voice_strike`, but
  the tick starts in `handpan_render` at a played strike, so the bass gets none.
- The side knock and the tak: they stay as they are.
- A tick from a resonance (PRD 0016): only a played strike makes it.
- A clang or a distortion of the note (a soft clip on hard strikes). On a real handpan this is the sound of a bad
  strike; players avoid it.
- More than 3 partials per voice (ADR 0007).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | A played strike (a pad or "A") with a strength above s0 makes the edge sound. Below s0 the sound is as today, bit for bit. Proposal: s0 = 0.7 (PRD 0003 M4: 80 % of real taps are within about 0.2 to 0.89, so about the hardest fifth of taps). |
| F2 | The level of the edge grows from 0 at s0 to its full level at strength 1, smoothly (proposal: with ((s − s0) / (1 − s0))²), so there is no step at s0. The full level: a peak 19 dB under the peak of a hard Ding (about 0.024). M1 had 16 dB, then 18 dB (Frederik: "a tiny tiny bit more quiet"), then 19 dB after test 1 ("another dB less"). |
| F3 | A: the tick is a third shell (5 inharmonic modes of 3 to 10 ms, between about 2.5 and 9 kHz, a noise burst of about 1 ms), the same for each note and for both sounds of F6. Its peak varies with the strike's noise only. |
| F4 | A: strikes in the same audio block (a chord) start one tick, at the largest strength. A new hard strike restarts the tick (as a new knock restarts its shell). |
| F5 | B: each hard strike starts a sparkle voice with 3 modes at fixed ratios above the note's partials (proposal: 5.4, 7.1, 9.6 × f), 30–80 ms long; a partial at or above 20 kHz is silent (TOP_HZ, PRD 0014). A pool of 2 sparkle voices; the oldest is reused. |
| F6 | The edge plays for the handpan and the steel pan only (Frederik after M1: the other sounds would not sound better with it). The kalimba, the santur and the guitar sound as today. |
| F7 | A damp or a choke does not stop a tick that already plays (it is shorter than a damp). Setup mode still opens in silence: the tick of the "A" strike has ended long before the 400 ms of the damp (PRD 0013). |
| F8 | The audio interrupt stays at or under 40 % in the busy case: `isr_max_cycles` at most 115,200 (ADR 0007). |
| F9 | `orba` keeps at least 512 bytes of flash free (PRD 0018 F14). Today: 1,280 bytes. |
| F10 | The drums, the bass, the drones and the rain stick render as before, bit for bit (`tools/render_drums.c`, `tools/render_ambience.c`, `tools/render_rainstick.c`). |
| F11 | `tools/render_handpan.c` checks F1, F2 and F4 and fails if one breaks: no difference against the render without the edge at strength 0.7 and below; the edge's peak at strength 1 within 1 dB of the chosen level; a chord of 3 hard strikes gives the peak of one tick; a hard strike takes the tick's noise in the handpan and the steel pan only (F6). The FNV hash of sound 1 changes only if its render has strikes above s0. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | A on the Mac: WAVs in `build/host/handpan/`: `hard_edge_ding_d4.wav` (the Ding, then D4, each at strength 1.0, 0.9, 0.8, 0.7, 0.5, 0.3, 1.2 s apart), `hard_edge_melody_<sound>.wav` for the 5 sounds (90 BPM eighths, a hard accent on each bar, a hard chord with "A" at 8.4 s). Each also as `_off.wav`, rendered by the code of `main` (no tick). With the proposals (s0 = 0.7, −16 dB); other values on request | Frederik picks by ear: keep A, change its values, or try B. **Built**, WAVs ready; Frederik: "it sounds nice", but only for the handpan and the steel pan, and "a tiny tiny bit more quiet": −18 dB, F6 changed |
| M1b | Only if Frederik rejects A: B as WAVs, the same files with `_b` | Frederik picks by ear. **Not needed:** Frederik keeps A |
| M2 | F1–F11 for the chosen candidate in `handpan.c`, the checks in `tools/render_handpan.c` | all host checks of CLAUDE.md pass; `make -C firmware/handpan` builds; F9. **A built** (the WAVs of M1 come from this code): all 12 host checks pass, the firmware builds, `orba` 1,084 bytes of flash free (was 1,280; the tick costs 196 bytes), `play` 1,036. Measured on the Ding: the tick 15.9 dB under the note at strength 1, 22.9 dB at 0.9, 34.8 dB at 0.8, nothing at 0.7 (all against the hard Ding); a hard chord of 3 gives one tick. Up to 0.7 the render is bit for bit as on `main` (its hash `76b1174c`). After M1 (F2 −18 dB, F6 two sounds): the tick 18.0 dB under the Ding at strength 1, 25.0 dB at 0.9, 36.9 dB at 0.8; `orba` 1,068 bytes free, `play` 1,020; the hash of sound 1 `9049d131`. After test 1 (F2 −19 dB): 19.0 dB at strength 1, 26.0 dB at 0.9, 37.9 dB at 0.8; the hash of sound 1 is now `94889932`; flash unchanged |
| M3 | Frederik checks it on the Orba | by hand, see Test session. Tests 1 and 2 done |

## Decision records

Taken with Frederik:

- **A first, B only if A does not please.** A reuses the shell code and costs little flash and load. B costs a voice
  pool, with 1,280 bytes of flash left.

Proposed, for Frederik's review:

- **Only above a threshold, with a smooth start.** The goal is a sound that only hard strikes have. A smooth curve
  from s0 avoids a step that the player could feel as a switch.
- **A: the same tick for each note.** The contact of a hand on steel does not depend much on the note. B is the
  candidate that follows the note.
- **No clang, no distortion.** A real handpan "clangs" when it is struck too hard. That is a sound players avoid, so
  the edge stays short and quiet.

## Open questions

1. s0 = 0.7: too early or too late? M1 renders 0.7 to 1.0 in steps, Frederik picks. **Closed:** 0.7
   stays (Frederik named no change), to check on the Orba.
2. The same edge for all 5 sounds (F6)? The guitar may sound odd with a metal tick. Proposal: the same for all in M1,
   none for the guitar if Frederik hears it so. **Closed:** the handpan and the steel pan only (Frederik).
3. Two PRDs without Frederik's check: PRD 0015 (battery reading) still waits for daily use. As with PRD 0014, OK to
   start 0020 next to it? **Closed:** yes (Frederik: "go, start with prd 0020").

## Technical notes

- **A in code (built).** `shell_def[2]`: modes at 2650, 3720, 4910, 6380 and 8270 Hz (10 to 3 ms), a pulse of
  0.1 ms, a noise burst of 0.8 ms low-passed at 9 kHz, a dry click 0.017, the gain 0.0085 (after test 1). `shells[3]`. In
  `handpan_render`, the strike loop keeps the largest strength of this block (`TICK_FROM` = s0 = 0.7) and starts the
  tick shell once, if the sound is in `TICK_SOUNDS` (F6), with `vel` = ((s − s0) / (1 − s0))² (F2, F4). The shell code renders it like the tak. Flash: 196
  bytes. RAM: one `struct shell`. Load: one shell of 5 modes for about 92 ms after a hard strike (−80 dB of the first
  mode), as a tak (PRD 0010 test 2: the handpan part 11.3 % with taks). Not measured on the Orba yet.
- **The host checks.** `render` in `tools/render_handpan.c` now sets the shared noise (`m_rng`) at each render, so a
  tick is the same in each render. The checks of PRD 0016 subtract renders; without this, the tick's noise differed
  between them. The tick level is measured above 2 kHz (2 high-passes), where the note has almost nothing: 59 dB under
  the note at strength 0.7.
- **B in code.** A sparkle voice is a `struct handpan_voice` with its own ratio table, rendered by the fused path
  (`render_fused`, PRD 0016): no drive, no keep. 2 voices: about 2 × 3 modes for up to 80 ms after a hard strike.
  Flash: a few hundred bytes.
- **Noise.** The shell uses `m_noise()` (the shared state `m_rng` in `modal.h`). Only `handpan.c` calls it today
 ; the other instruments use `m_noise_from` with their own state. So the tick changes the noise of a
  later knock or tak only, and F10 holds.
- **Load in per-sample loops.** Integer counters, no float compares (PRD 0008: each costs a `vmrs` and a branch).

## Test session

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin` (Vol+ held at power-on for DFU). Read the status
with `python3 tools/read_status.py` before you flash `build/fw/orba.bin` back.

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `play` | M3 | On the speaker, the handpan sound, Kurd at D3. Strike the Ding hard, medium and soft, several times each: a tick on the hard ones only? Hard accents in a melody, a hard chord with "A": one tick, no rattle? Try the steel pan, the kalimba and the guitar. Then the same in headphones. Then the busy case for a minute: drums 8, bass 8, a drone, room 100 %, many hard notes and chords. End with both volume buttons and read the status | `isr_max_cycles` at most 115,200 (40 %); `debug[19]` above 5 % (the band ran); no errors. Frederik: more like steel, or a list of what to change **Done** (189 s, ended by the buttons; the tick at −18 dB): no fault, no restart, no audio, I2C or CapSense error. `isr_max_cycles` 104,922 (36.4 %, under 115,200; PRD 0018: 36.1 %). The slowest block: drums and bass 12.0 %, ambience 2.5 %, handpan 13.7 %, room 7.2 %, limiter 0.8 %; at most: drums and bass 14.4 %, ambience 11.5 %, handpan 17.5 % (PRD 0016 test 3: 14.4 %), room 7.4 %, limiter 0.9 %. The band ran (`debug[19]`). Frederik: "it feels quite nice, both on steel drum and handpan", the tick "can still go more quiet. Maybe another dB less?": F2 now −19 dB |
| 2 | `play` | M3 | After the change to −19 dB. Play the handpan and the steel pan with hard accents, as in test 1, for a minute or two. No busy case needed (the load does not change). End with both volume buttons and read the status | no errors. Frederik: the level of the tick right, or another step **Done** (65 s, ended by the buttons): no fault, no restart, no audio, I2C or CapSense error; `isr_max_cycles` 69,453 (24.1 %, no band). Frederik: "it sounds superb. Especially without headphones. It feels just better while being very subtle." PRD done |
