# Looper PRD 0005: the held chord follows the tilt

- Status: done, checked by Frederik on the Orba (test 1). M1 and M2 on `feat/looper-prd-0004-0006`, after
  [looper PRD 0004](0004-coin-and-jump.md) (Frederik asked for 0004, 0005 and 0006 one after another); M3 by Frederik
  (`keys_sweep.wav` not checked by ear)
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) ([Tilt](0001-looper.md#tilt): "The chord takes the tilt at the strike
  and keeps it")
- Touches: `firmware/looper/loop.c` (the held chord follows `tilt.dir`, the log), `tools/test_looper.c`, `tools/render_looper.c`, `spec/looper/prds/0001-looper.md`
  (Tilt, F9), `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is
  released.

## Problem

On keys, the chord takes the tilt at the strike and keeps it (looper PRD 0001, F9). To hear another chord change,
you must tilt and strike again. To find the chord that fits the song, you strike the pad once for each of the 8
directions. This is slow, and the loop goes on while you search.

## Goal

1. On keys, you hold a pad and tilt the Orba. The chord changes at once to the chord of the new direction. You hear
   all 8 changes with one strike.
2. While the loop records, the loop gets what you hear: each chord change on the nearest 16th.

## Users

| User | Wants |
| --- | --- |
| Frederik | to find the right chord change by ear, with one finger on the pad |

## User stories

1. I pick keys and hold pad 4 (C in C major). I hear C. I tilt to the right: I hear Cmaj7 at once. I tilt toward me:
   Csus4. I go back to flat: C. I did not strike again.
2. The loop plays. I tap "A" (overdub), hold pad 4 for one bar and tilt to the right on beat 3. I tap "A" again: the
   loop plays C on beats 1 and 2 and Cmaj7 on beats 3 and 4.
3. I hold pad 4 and pad 5. I tilt to the left: both chords change.
4. I lift the finger. The chord fades out with its release. A tilt now changes nothing that sounds; the next strike
   takes the tilt, as before.

## Scope

### In scope

- Keys on scales 1–7: a held chord follows the 8 tilt directions and flat, live and in the recording.

### Out of scope

- Bass and lead: the tilt octave stays at the strike.
- Keys on scale 8 (chromatic): the tilt octave stays at the strike, as on the lead.
- Chord notes of the loop: they play as recorded. The tilt changes only the chords you hold.
- A chord preview with no pad held.
- Lights for a chord change.

## How it works

### The change

- A held keys pad keeps its scale step, its root and the strength of its strike.
- When `tilt.dir` changes, each held keys pad computes the chord of the new direction (`keys_chord`).
- All notes start again: the notes of the old chord stop (their release), and the notes of the new chord start, with
  the strength of the strike. A note that is in both chords stops and starts too.
- The direction comes from `keys_tilt` as it is: 100 ms smoothing, on past 25°, flat below 20°, a direction holds
  within 30° of its middle.

### Recording

- While the loop records (first take or overdub), the notes of the old chord end (`looper_off`) and the notes of the
  new chord start (`looper_on`) at the time of the change, on the nearest 16th.
- Undo removes the changes with their layer. Each change counts toward the note limit of the loop.
- In the empty, stopped and play states, the change is live only.
- No new save format: the changed chord is plain notes.

### The sounds

- The 8 keys sounds of looper PRD 0002 take the change as it is. The arpeggio (sound 2) plays the notes held at
  each step. The strum (sound 4) strums all notes that start together, 20 ms apart, so each change is strummed
  as a new chord.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | On keys (scales 1–7), when the tilt direction changes, each held chord changes to the chord of the new direction at once: all notes of the old chord stop, all notes of the new chord start with the strength of the strike. |
| F2 | While the loop records, the notes of the old chord end and the notes of the new chord start in the loop at the change, on the nearest 16th, in the current layer. Undo removes them with the layer. In the other states the change is live only. |
| F3 | After the release, the tilt changes nothing that sounds. The next strike takes the tilt, as before. |
| F4 | Bass, lead, drums and chromatic keys do not change. |
| F5 | The log has a row for each chord change (pad, old and new direction). |
| F6 | Host checks: `test_looper.c` checks the notes that end and start when a held chord changes direction, a change in a take and an overdub (steps, lengths, undo), and a sweep through all 8 directions while a pad is held. `render_looper.c` writes `keys_sweep.wav`: one held chord through the 8 directions, in each of the 8 keys sounds. |
| F7 | The audio load stays within 40 % (ADR 0007 of `firmware/handpan`). `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F2, F6 as failing host checks | they fail on the branch point |
| M2 | F1–F7 in `loop` | the host checks pass, `make -C firmware/looper` and `make -C firmware/handpan`; `keys_sweep.wav` by ear |
| M3 | Test 1 on the Orba with `loop`: the user stories | Frederik, by hand; the chord changes in the log; `isr_max_cycles` at most 115,200 |

## Built

On branch `feat/looper-prd-0004-0006`, after [looper PRD 0004](0004-coin-and-jump.md).

- `keys.c`, `keys.h`: `struct held` (the notes, the scale, the step, the tilt, the root) and `keys_follow`: a new
  direction gives the chord of that direction; the same direction, no notes or scale 8: no change.
- `loop.c`: a pad keeps its `struct held`, its sound and the strength of its strike. After each accelerometer sample,
  `follow` changes each held keys chord to the new direction: the old notes off (`voices_off`, `looper_off`), the
  new ones on (`voices_on`, `looper_on`), all with the strength of the strike. Log kind 7: a change (pad, the new
  and the old direction, the first note).
- The tilt of [looper PRD 0004](0004-coin-and-jump.md) ignores a jump of more than 0.3 g and the 80 ms after it, so
  a strike does not move the direction (the second risk below).
- `tools/test_looper.c`: the change and no change (same direction, after the lift, scale 8), a change in a take
  and in an overdub (steps 0 and 8, length 8 each), its playback, undo, and a sweep through the 8 directions with
  `keys_tilt` (9 changes, each to its chord). `tools/render_looper.c`: `keys_sweep.wav` (D held through the 8
  directions and flat, 400 ms each, in the 8 sounds).
- `loop.bin` and `looper.bin` about 33 KB of 64 KB.

Test 1 (`loop`, checked by Frederik on the Orba: "all as expected working fine"): 12 chord changes,
all while overdubbing; a sweep through 7 directions on one strike, about 1 s each. One passing direction: toward-left
to toward, then flat 11 ms later. `keys_sweep.wav` not checked by ear.

 A known limit, as the decision records say: a change less
than half a 16th after the strike gives the old chord a length of one 16th from the same step, so both chords start
together in the loop. The log of test 1 shows how often.

### Test checklist (image `loop`)

1. Keys, hold pad 4: tilt right, toward, flat. The chord changes each time, without a new strike.
2. Hold two pads, tilt left: both change.
3. Overdub one bar, tilt right on beat 3: the loop plays the change on beat 3.
4. Lift the finger, tilt: nothing sounds. Strike again: the new strike takes the tilt.
5. Bass, lead and scale 8: as before.

## Decision records

Taken with Frederik:

- **The loop records what you hear.** A chord change is recorded as notes that end and start on the nearest 16th.
  The other options: the loop keeps the chord of the strike (the change only to find a chord), or the chord held at
  the release for the whole note.
- **All notes start again at a change.** Each change sounds like a new strike of the new chord. The other option:
  the notes in both chords sound on, and only the changed notes start.
- **No settle time.** The chord follows `keys_tilt` as it is. A tilt from right to toward passes "toward and right"
  and plays its chord for a moment. If test 1 shows that this sounds bad or fills the loop with short notes, a
  direction must hold for about 50 ms before the chord changes.

## Risks

- **Passing directions.** A quick tilt can pass one or two directions. In a recording, each gives notes of at least
  one 16th. The log of test 1 shows how often.
- **The tilt while you play.** A strike shakes the body a little. If a strike moves the direction, the chord changes
  just after the strike. Before this PRD such a move was not audible, so no test looked for it.

## Open questions

None.
