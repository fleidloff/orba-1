# Looper PRD 0004: the coin and the jump

- Status: done, checked by Frederik on the Orba (test 1). M1 and M2 on `feat/looper-prd-0004-0006`, with
  [looper PRD 0005](0005-chord-follows-the-tilt.md) and [looper PRD 0006](0006-calmer-long-press.md) (Frederik asked
  for the three one after another, before PRD 0002 and 0003 are checked); M3 by Frederik
- Owner: Frederik
- From: [PRD 0026](../../handpan/prds/0026-8-bit-mode.md) of `firmware/handpan` (8-bit mode, sound 8 on pad 4)
- Changes: [looper PRD 0001](0001-looper.md) (the knocks were out of scope)
- Touches: new `firmware-2/bump.c/h` (a copy of `firmware/bump.c/h`), `firmware-2/loop.c` (the knock in
  `read_imu`, record it, the status block and the log), `firmware/looper/voices.c/h` (the coin and the jump as drums 8
  and 9), `firmware/looper/Makefile`, `tools/test_looper.c`, `tools/render_looper.c`, `spec/looper/docs/architecture.md`,
  `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

In `firmware/handpan` with 8-bit mode, a knock on the side plays a coin and a knock from below plays a jump. Frederik:
"super fun". The looper is all 8-bit, but a knock on the body plays nothing.

## Goal

1. A knock on the side plays the coin. A knock from below plays the jump. Both sound and feel exactly as in 8-bit
   mode of `firmware/handpan`.
2. While the loop records, a knock is recorded as a note, and the loop plays it back.

## Users

| User | Wants |
| --- | --- |
| Frederik | the coin and the jump of the 8-bit mode in the looper, as accents in a loop |

## User stories

1. I knock on the side of the Orba: I hear the coin, two quick high notes. I knock from below: I hear the jump, a
   note that rises an octave. A soft knock is quiet, a hard knock is loud.
2. The loop plays. I tap "A" (overdub) and knock on the side on beat 4 of each bar. I tap "A" again: the coin plays
   on beat 4 of each bar, as loud as I knocked.
3. I hold "A" and release after 0.8 s (undo): the coins go with their layer.
4. I play keys with a tilt to the right and knock on the side: the chord stays the same.

## Scope

### In scope

- The knock detection of `firmware/handpan` (`bump.c`, PRD 0003 and PRD 0010 there), copied to `firmware/looper`.
- The coin and the jump of PRD 0026, with the same notes, timing and level against the lead.
- Knocks recorded into the loop, as drum notes.

### Out of scope

- The 8-bit sparkle (the rain stick of PRD 0026 F14): the looper uses the tilt for the chords and the octave.
  Turning the Orba over does nothing.
- Lights for a knock: `firmware/handpan` has none.
- Other sounds for a knock, or a menu for them.

## How it works

### The knock

- The same detection as `firmware/handpan`: `bump_sample` on each accelerometer sample (416 Hz). A knock of 1.5 g or more
  is a bump; from below (along Z) it is a tak, else a side knock. A knock within 20 ms after a pad or "A" touch is
  a pad strike and is dropped. After a knock, 80 ms without a new one.
- The strength of the knock (0.3..1) sets the volume in 16 steps, as `vol_of` in `firmware/handpan/handpan.c`.

### The sounds

Exactly the values of `coin()` and `jump()` in `firmware/handpan/handpan.c`:

- **Coin:** a 50 % pulse, B5 (987.77 Hz) for 60 ms, then E6 (1318.51 Hz), volume steps of 27 ms.
- **Jump:** a 50 % pulse from G4 (392 Hz) up to G5 (784 Hz) in 40 ms, volume steps of 10 ms.
- **Level:** the coin and the jump have the same level against the 8-bit lead as in `firmware/handpan` (A-weighted).
  The looper's lead gain is not the gain of `firmware/handpan`, so the gains are set by a measurement, not copied.
- One voice each. A new coin restarts the coin voice; the same for the jump.

### Recording

- A knock is a drum note: drum 8 is the coin, drum 9 the jump (`pitch` of `struct lnote`; the hand-played drums are
  0..7). Its strength is `vel`. Its length is one 16th.
- It is recorded exactly as a drum strike on a pad: in the first take and in an overdub, on the nearest 16th, in
  the current layer. Undo removes it with its layer. It counts toward the note limit of the loop.
- In the empty, stopped and play states, a knock plays live only, as a pad strike.
- A knock does not change the picked instrument, does not open or close a menu, and does not count as a touch for
  the 4 s close of a menu.
- **No new save format:** `pitch` is a byte, and an older loop has no drum 8 or 9. The saved block stays at the
  version of PRD 0002 and PRD 0003.

### The tilt

- A knock shakes the body up to about 4 g for 40–50 ms. The tilt (`keys_tilt`) must not take this as a new chord
  direction or a new octave. If the smoothing of `keys_tilt` does not stop it, the tilt ignores the samples of a
  knock (the bump's 80 ms gap).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | A side knock plays the coin, a knock from below plays the jump, with the notes and timing of `firmware/handpan/handpan.c`. The volume follows the strength in 16 steps. |
| F2 | The coin and the jump are within 1 dB(A) of their level against the 8-bit lead in `firmware/handpan` (the lead of sound 1 in the looper against the lead of PRD 0026). |
| F3 | `firmware-2/bump.c/h` is a copy of `firmware/bump.c/h`, byte for byte. `tools/test_bump.c` passes with both. |
| F4 | While the loop records (first take or overdub), a knock is recorded as drum 8 (coin) or 9 (jump) with its strength, on the nearest 16th, in the current layer. Undo removes it with its layer. In the other states it plays live only. |
| F5 | A loop knock plays back with the sound and the volume of the live knock. |
| F6 | A knock does not change the instrument, the menus, the chord direction or the octave. |
| F7 | A saved loop with knocks loads with its knocks. A loop saved before this PRD loads as before. |
| F8 | The status block counts side knocks, taks and dropped knocks; the log has a row for each knock (peak, strength, axis, tak or side), as in `firmware/handpan/play.c`. |
| F9 | Host checks: `test_looper.c` records knocks in a take and an overdub, undoes them, and feeds the knock shapes of `test_bump.c` (from the logs of PRD 0003 and PRD 0010) on all 3 axes through `keys_tilt` (no change of chord or octave). `render_looper.c` renders the coin and the jump soft and hard, checks F2 and writes `coin_jump.wav`. |
| F10 | The audio load stays within 40 % (ADR 0007 of `firmware/handpan`). `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F3, F4, F6, F7, F9 as failing host checks | they fail on the branch point |
| M2 | F1–F10 in `loop` | the host checks pass, `make -C firmware/looper` and `make -C firmware/handpan` |
| M3 | Test 1 on the Orba with `loop`: the user stories | Frederik, by hand; the knocks counted in the status block; `isr_max_cycles` at most 115,200 |

## Built

On branch `feat/looper-prd-0004-0006`.

- `firmware/shared/bump.c/h`: copies of `firmware/shared/bump.c/h`, byte for byte (F3). `tools/test_bump.c` passes with both.
- `looper.h`: `DRUM_COIN` (8), `DRUM_JUMP` (9), `DRUMS` (10). `looper.c`: a saved drum note may be 0..9 (F7). The
  recording needed no change: a knock goes through `looper_on` as a drum strike, with pad 0.
- `voices.c`: the coin and the jump with the values of `coin()` and `jump()` in `firmware/handpan/handpan.c` (the same
  gains: the lead of sound 1 has the gain and the first 250 ms of the lead of PRD 0026), the volume as `vol_of` there
  (linear in the strength). Two more drum voices: a new coin restarts the coin.
- `loop.c`: `bump_sample` on each accelerometer sample, before `keys_tilt`. A knock plays at the volume the loop
  gives it back (its `vel`), and is recorded while the loop records. It does not touch the instrument, the menus or
  the time of the last touch. Status `debug[31]` coins, `[32]` jumps, `[33]` knocks dropped after a touch. Log kind 6:
  a shake above 0.8 g, as `firmware/handpan/play.c` (the fields in the comment at the top of `loop.c`).
- `keys.c` (F6): the smoothing of `keys_tilt` alone did not hold. A knock along X on a tilt of 21° away and 21° right
  turned the direction. Now a jump of more than 0.3 g from one sample to the next (a knock jumps 0.5 g or more, a
  tilt by hand about 0.02 g) and the 80 ms after it do not count. This also keeps a pad strike from moving the
  direction (a risk of [looper PRD 0005](0005-chord-follows-the-tilt.md)).
- `tools/test_looper.c`: knocks in a take and an overdub, undo, the saved bank, and both knock shapes of
  `test_bump.c` on ±X, ±Y, ±Z at 8 tilts. `tools/render_looper.c`: `coin_jump.wav` (soft and hard), the notes, and
  F2: against the lead, the coin +4.5 dB(A) and the jump +3.8 dB(A), the same as in `firmware/handpan` (0.0 dB apart).
- `loop.bin` 32,464 bytes, `looper.bin` 32,544 bytes of 64 KB.

Test 1 (`loop`, 2.6 min, checked by Frederik on the Orba: "all as expected working fine"): 3 coins,
1 jump (5.3 g, full strength), no knock dropped, no knock from a pad strike; 11 shakes of 0.8–1.5 g (handling) played
nothing. `isr_max_cycles` 104,992 of 115,200 (the slowest block of the voices 101,981, with the sounds of PRD 0002;
test 1a of PRD 0001 had 35,951).

### Test checklist (image `loop`)

1. Knock on the side: the coin. Knock from below: the jump. Soft quiet, hard loud.
2. Overdub with a coin on beat 4 of each bar: it plays back, as loud as you knocked. Undo: the coins go.
3. Keys, tilted to the right: knock on the side and from below. The chord stays.
4. Tap pads hard while nothing else moves: no coin, no jump.
5. Read the status: `debug[31..33]`, `isr_max_cycles` at most 115,200.

## Decision records

Taken with Frederik:

- **The coin and the jump exactly as in 8-bit mode of `firmware/handpan`.** The looper is all 8-bit, so they always play;
  there is no sound to pick.
- **No 8-bit sparkle.** The looper uses the tilt for the chords and the octave.
- **A knock is recorded into the loop**, as a pad note. The other option was live only, as in `firmware/handpan`.

Proposals in this draft, for Frederik's review:

- **A knock is a drum note (8 and 9), not a fifth instrument.** So undo, the layers and the save format work as
  they are, and the note stays 8 bytes.
- **A knock does not keep a menu open.** A knock is often an accent while you play, not a pick.

## Open questions

None.
