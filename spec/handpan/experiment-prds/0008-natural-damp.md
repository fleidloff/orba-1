# Experiment PRD 0008: A natural damp: the high partials stop first

- Status: parked. Was PRD 0018. Built on the branch `feat/prd-0018-0019-damp-and-speaker`
  (commit 7736990, not pushed, not merged), together with
  [experiment PRD 0009](0009-low-notes-on-the-speaker.md), and checked on the host. Dropped after M1 by ear:
  T = 60 ms sounded best, but Frederik could hardly hear a difference to the damp of `main`, so the simpler damp
  stays
- Owner: Frederik
- Changes: [PRD 0003](../prds/0003-handpan-with-9-notes.md) (the damp of user story 3 and F14 keeps its trigger, it gets a new
  sound)
- Touches: `firmware/handpan/handpan.c`, `firmware/handpan/handpan.h` (the comment at `handpan_damp`), `tools/render_handpan.c` (new
  checks, new WAVs, the FNV hash of sound 1)

## Problem

A finger that stays on a pad for 400 ms damps the note (PRD 0003, `touch.c`). Today the damp sets the same decay on
all 3 partials: `fade(n, DAMP_MS)` in `handpan.c`, a time constant of 30 ms for each partial. The note gets quieter,
but its timbre does not change while it fades. This sounds like a volume gate, not like a hand.

On a real tonefield, a finger takes energy out of the high modes faster than out of the low mode. The sound gets
duller as it fades: the bright partials go first, and the fundamental stops a little later, with a soft "thud" at the
end.

## Goal

1. A damped note fades like a finger on steel: it gets duller as it gets quieter.
2. A damp stays a damp: the note stops quickly, it does not ring on.

## Users

| User | Wants |
| --- | --- |
| Frederik | a damp that sounds like a hand on the instrument, with no change to how he plays it |

## User stories

1. I strike D4 (handpan sound) and leave my finger on the pad. After 400 ms the note fades. First the bright part
   goes, then the low tone stops a moment later. It does not sound like a volume knob turned down.
2. I play a fast melody and damp some notes on purpose. The damped notes sound muted and soft, not cut.
3. I pick the bell or the kalimba (pad 4 menu) and damp a note. Its high "ping" goes at once, the low tone stops
   just after it.
4. I hold "A" and touch a pad to open setup mode. The Ding stops as fast and as clean as before.

## Scope

### In scope

- The damp by a finger that stays on a pad or on "A" (`handpan_damp`), for all 8 sounds.

### Out of scope

- When a damp starts (400 ms, `DAMP_MS` in `touch.c`). Only its sound changes.
- The choke ("A" opens setup mode, `CHOKE_MS` 8 ms): setup mode must open in silence, fast.
- The stop of the bass (`handpan_voice_fade` in `bass.c`, 60 ms when the band stops).
- A contact sound of the finger (a noise or a thud of its own). That is the strike sound idea, a PRD of its own.
- A damp by pressure or a partial damp (a light finger). The pads give no pressure value that we trust after the
  strike (PRD 0003, Decision records).
- More than 3 partials per voice ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | A damp gives each partial its own time constant: T / r, with r the frequency ratio of the partial in the current sound (`sounds[].ratio`). The fundamental (r = 1) gets T. Proposal: T = 40 ms. With the handpan sound this is 40, 20 and 13 ms; with the kalimba 40, 6.4 and 2.3 ms. |
| F2 | A damped note is below −60 dB of its level at the damp within 6.9 T (276 ms at T = 40 ms; today 207 ms). |
| F3 | The damp makes no click: it changes the decay of each partial, not its level. At the damp, no sample-to-sample step is larger than the largest step in the 10 ms before it. |
| F4 | After the damp, the sound gets duller: the energy of partials 2 and 3 against the energy of the fundamental falls from block to block. |
| F5 | F1–F4 apply to all 8 sounds with the same T. Through the ratios, each sound damps in its own way. |
| F6 | The choke (`CHOKE_MS`) and the stop of the bass (`bass.c`) sound as before, bit for bit. `tools/render_drums.c` passes without a change. |
| F7 | The resonance of PRD 0016 does not change: a damped note does not resonate (PRD 0016 F4), and what a damped note drives fades with it. |
| F8 | The audio interrupt does not get slower: the new decays are set once at the damp, not per sample. `isr_max_cycles` stays at most 115,200 in the busy case ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). |
| F9 | `tools/render_handpan.c` checks F1–F7 and fails if one breaks. The FNV hash of sound 1 changes to the new render (its renders include damps). |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | On the Mac: WAVs in `build/host/handpan/`. `damp_today.wav` (the damp of `main`) against `damp_t30.wav`, `damp_t40.wav` and `damp_t60.wav`: each one is a melody with damped notes in the handpan sound, then the Ding damped in each of the 8 sounds | Frederik picks T by ear (F1, F2). **WAVs ready.** Also `damp_t40_sqrt.wav` (T / √r, open question 2). `tools/render_handpan.c` writes `damp.wav` with the built T (= `damp_t40.wav`); the other WAVs were rendered once from copies of `handpan.c` with another T or rule, and from `main`. **Done.** Frederik: T = 60 ms sounds best, but he can hardly hear a difference to `damp_today.wav`. Dropped |
| M2 | F1–F9 in `handpan.c`, the checks in `tools/render_handpan.c` | the project's host checks pass; `make -C firmware/handpan` builds. **Done:** all host checks of CLAUDE.md pass, the firmware builds (with ADR 0009, proposed, on the branch only: the flash was full with experiment PRD 0009). The time constants come from the voice itself (the ratio of its tuned frequencies), so a ringing note keeps the damp of the sound it was struck in. Measured with a damp at 60 ms (at 400 ms the kalimba overtone has already died): within 15 % of T / r in all 8 sounds; −60 dB in 276 ms; the largest step after the damp 0.74 to 0.96 of the one before; the upper partials fall against the fundamental in each 10 ms window. The choke and the bass fade render bit for bit as on `main` (hash `b81035d7`); new hash of sound 1 `5055da1a`. PRD 0016's F4 check now compares from 750 ms (was 700 ms): a damped note now ends 276 ms after the damp |
| M3 | Frederik checks it on the Orba | by hand, see Test session. Not done (dropped after M1) |

## Test session

| Test | Image | What Frederik does | What we read |
| --- | --- | --- | --- |
| 1 | `play` | On the speaker (the speaker sound of experiment PRD 0009 is on in this image; a short press of both volume buttons switches it off and on). Play freely with the handpan sound, and damp notes on purpose: soft and hard, in the middle and at the edge. Then damp a note in each of the 8 sounds (pad 4 menu). Then "A" + a pad: setup mode opens in silence. Then the busy case (drums 8, bass 8, a drone, room 100 %, chords) | `isr_max_cycles` at most 115,200; `debug[1]` (touch to sound) and `debug[3]` (longest main-loop pass) about as in PRD 0016 (ADR 0009). Frederik: does the damp sound like a hand? Too long, too short? |

After the test, flash `orba` back.

## Decision records

Taken with Frederik, after M1:

- **Keep the damp of `main` (30 ms for every partial).** At T = 60 ms the upper partials of the handpan sound fade in
  30 and 20 ms, close to today's 30 ms; only the fundamental rings a little longer. The per-partial rule is not
  audible enough for its code. If a damp should ever ring longer, change `DAMP_MS` in `handpan.c` alone.

Proposed, before M1:

- **Time constant by frequency ratio (T / r), not a fixed list per partial.** A finger damps high modes more than low
  modes. The ratio rule gives each of the 8 sounds a damp that fits its own partials, with one value to set by ear.
- **Only the finger damp changes.** The choke must stay fast and silent for setup mode. The stop of the bass is a
  band event, not a hand. Both stay as they are, so no other PRD changes.

## Open questions

1. T: 30, 40 or 60 ms? Proposal: 40 ms. Frederik picks by ear in M1. **Closed:** 60 ms sounded best, but
   hardly different from `main`: dropped.
2. Is T / r too steep for the kalimba and the marimba (their upper partials have ratios of 6 to 18, so they stop in
   a few ms)? Proposal: hear it in M1. If it sounds cut, use T / √r for all sounds.
3. Does the bass stop get the same rule? Proposal: no (out of scope). Ask again if the bass stop sounds like a gate
   next to the new damp.
