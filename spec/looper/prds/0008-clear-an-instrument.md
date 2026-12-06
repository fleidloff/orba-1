# Looper PRD 0008: clear an instrument, a free groove

- Status: done, checked by Frederik on the Orba (test 1: "think it is all fine"; the free
  groove in its log; the clear of an instrument in a second try: "it works"). M1 and M2 on
  `feat/looper-prd-0008-clear-an-instrument`; M3 by Frederik
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) (a hold of "A" undoes the last layer),
  [looper PRD 0002](0002-sounds-and-grooves.md) (a groove on an empty loop sets its length),
  [looper PRD 0003](0003-eight-patterns.md) (a pattern with only a groove),
  [looper PRD 0006](0006-calmer-long-press.md) (the release after 1.2 s undoes)
- Touches: `firmware/looper/looper.c/h` (clear an instrument, the free groove, the check of a saved pattern),
  `firmware/looper/loop.c` (the instrument to clear, the lights of a free groove), `tools/test_looper.c`,
  `tools/render_looper.c` (the grooves start on an empty loop), `spec/looper/docs/architecture.md`,
  `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

Found in test 1 of looper PRD 0007:

1. A hold of "A" undoes the last layer. To take out one instrument (a bad keys part over good drums and bass), you
   must undo layer by layer, or clear the whole pattern.
2. A groove on an empty pattern sets the loop length at once (its 1 or 2 bars). Frederik wants to set the length
   with the next instrument he records, for example 4 bars of keys over the groove.

## Goal

1. A hold of "A" clears the picked instrument from the current pattern, in all its layers.
2. A groove on an empty pattern plays at once, but the next take sets the loop length.

## Users

| User | Wants |
| --- | --- |
| Frederik | to take out one instrument and play it again; to jam over a groove before the loop has a length |

## User stories

1. Drums, bass and keys play. The keys are bad. Keys is the picked instrument. I hold "A" until all pads are red
   and let go: the keys are gone, drums and bass play on.
2. Drums are picked. I hold "A" and let go: the hand-played drums, the knocks and the groove are gone.
3. Only keys are in the pattern. I clear the keys: the pattern is empty, as after a full clear.
4. The pattern is empty. I pick groove 1: it plays at once. I play keys over it for a while. I tap "A" (red): the
   first take, the groove goes on in place of the click. I play 4 bars of keys and tap "A": the loop is 4 bars long,
   the groove fills them.
5. A free groove plays. I double tap "A": it stops. I tap "A": it plays again.
6. I switch to a pattern with only a groove: it plays at once, from its first beat.

## Scope

### In scope

- The release of a hold of "A" after 1.2 s clears the picked instrument (in place of undo).
- Drums: the hand-played drums, the knocks (drums 8 and 9) and the groove.
- A free groove: a groove with no loop length, on an empty pattern.

### Out of scope

- Undo. It goes; clear of an instrument takes its place.
- The full clear (double tap, the second tap held 1.2 s): it stays.
- The 1.2 s, the red pads and the sounds of looper PRD 0006: they stay (the undo sound is now the sound of a clear of
  an instrument).
- A clear of one instrument in all patterns at once.

## How it works

### Clear an instrument

- The release of "A" after 1.2 s, with no menu pad, clears the instrument picked in the menu (`menu.inst`) from the
  current pattern: all its notes in all layers, also those of an overdub that runs. Layers left with no notes go.
- Drums: the hand-played drums, the knocks and the groove (also a groove that waits for the next bar).
- If no instrument is left (no notes, no groove), the pattern is empty: the loop stops and its length is gone, as
  after a full clear.
- Otherwise the loop goes on in its state: play stays play; an overdub stays an overdub. The length stays.
- In the first take, the release takes the take back, as undo does today (the pattern is empty).
- An instrument with no notes in the pattern: nothing happens, no sound.
- Its notes that sound end at once (`LEV_ALL_OFF` for the loop notes).

### The free groove

- A groove picked on an empty pattern plays at once, from its first beat, and repeats. The pattern has no length.
- "A" tapped while it plays starts the first take. The groove goes on in place of the click, and the loop starts on
  the groove's start, as in a first take today (looper PRD 0002). The take sets the length (looper PRD 0001: whole
  bars).
- A double tap stops it; a tap starts it again from its first beat.
- Another groove picked while it plays comes at the end of its bar, as on a playing loop. The same groove again turns
  it off: the pattern is empty.
- It is saved with the pattern. In the pattern menu it counts as used (dim). A switch from a free groove comes at the
  end of its bar; a switch to it starts it from its first beat.
- Lights: as a playing loop (green), stopped as a stopped loop (dim green).
- A clear of the drums takes it (the pattern is empty).

### The saved bank

- A pattern with a groove and no length is valid. The bank keeps its format: `length` 0 and `groove` 1..8.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The release of "A" after 1.2 s without a menu pad clears the picked instrument from the current pattern (all layers, also the overdub that runs); layers with no notes go. Undo is gone. |
| F2 | A clear of drums takes the hand-played drums, the knocks and the groove (also a waiting one). |
| F3 | With nothing left, the pattern is empty. Otherwise the loop keeps its state and length. |
| F4 | In the first take the release takes the take back; an instrument with no notes: nothing, no sound. |
| F5 | A groove on an empty pattern plays at once with no length; the next take sets the length, the groove in place of the click; the loop starts on the groove's start. |
| F6 | A free groove: double tap stops, tap starts from its first beat; a new groove at the end of its bar; the same one again turns it off. |
| F7 | A free groove is saved with its pattern, dim in the pattern menu; a switch from it at the end of its bar, to it from its first beat. |
| F8 | The full clear, the 1.2 s, the red pads and the sounds of looper PRD 0006 stay. |
| F9 | Host checks: `test_looper.c` checks F1–F7 (a clear of each instrument, of drums with a groove, of the last one, in an overdub, in a first take; the free groove: take, stop, start, a new groove, off, save and load, switch). |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F9 as failing host checks | they fail on the branch point |
| M2 | F1–F8 | the host checks pass, `make -C firmware/looper`, `make -C firmware/handpan` unchanged |
| M3 | test 1 on the Orba with `loop`: the user stories | Frederik, by hand |

## Built

On branch `feat/looper-prd-0008-clear-an-instrument`, branched from `main` (with looper PRD 0007).

- `looper.c/h`: `clear_inst` in place of `undo`: the notes of the instrument out of all layers, a layer with no
  notes goes (not the overdub that runs), held notes end first (their index changes). `looper_a_up` takes the picked
  instrument. A free groove is `LOOP_PLAY` or `LOOP_STOP` with `length` 0 and a groove; `free_groove` plays it, wraps
  it after its last 16th (a start flash each pass) and starts a new groove or the next pattern at the end of a bar.
  `arm` keeps the clock of a free groove; `unarm` takes a take back to it. The bank saves and checks a pattern with a
  groove and no length; its tempo, scale and root come back with it.
- `loop.c`: the picked instrument to `looper_a_up`; after a clear of an instrument a finger still on a pad records
  nothing more of its note (as after a switch). Status `debug[4]` counts the clears of an instrument.
- `tools/test_looper.c`: F9 (fail on `main`, pass here); the undo checks changed to the new rule.
- `tools/render_looper.c`: the groove WAVs stay loops of the groove's length, so their fills stay (a free groove has
  no fill).
- Checks: `test_looper`, `render_looper`, `test_bump2` pass; `make -C firmware/looper` (`looper` 47,564 bytes of code);
  `make -C firmware/handpan` unchanged (`orba.bin` the same bytes).

### Test 1 on the Orba (`loop`)

1. Drums, bass and keys in a pattern. Pick keys, hold "A" until red, let go: the keys are gone, drums and bass play on.
2. Pick drums and do it again: the hand drums, the knocks and the groove are gone.
3. Clear the bass too: the pattern is empty (dim white).
4. Pick a groove on an empty pattern: it plays at once. Play keys over it, tap "A", play 4 bars, tap "A": a loop of
   4 bars, the groove fills it.
5. A free groove: double tap stops, tap starts it from beat 1. Pick another groove: it comes at the end of the bar.
6. Leave a free groove in a pattern, switch away and back, turn the Orba off and on: it comes back.

## Decision records

Taken with Frederik:

- **A hold of "A" clears the picked instrument, not the last layer.** Undo goes: a clear of one instrument is more
  useful.
- **A clear of drums takes the hand-played drums, the knocks and the groove.**
- **The last instrument cleared: the pattern is empty**, as after a full clear. Not a silent loop that keeps its
  length.
- **A groove on an empty pattern sets no length**: the next take does.
- **A free groove is saved with its pattern.** It stops and starts with "A".

Taken by Claude while building, for Frederik's review:

- **In the first take over a free groove, a clear takes the take back and the groove plays on.** With drums picked
  the groove goes too. A tap with no note in the take, or a double tap, also goes back to the free groove (playing or
  stopped), not to an empty pattern.
- **A switch to a free groove from a stopped or empty pattern waits stopped**, as a loop does (looper PRD 0003); from
  a playing pattern it plays from its first beat at the end of that pattern.
- **A free groove flashes at the start of each pass**, as a loop does.

## Open questions

None.
