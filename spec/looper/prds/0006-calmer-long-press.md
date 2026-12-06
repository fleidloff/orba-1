# Looper PRD 0006: a calmer long press on "A"

- Status: done, checked by Frederik on the Orba (test 1). M1 and M2 on `feat/looper-prd-0004-0006`, after
  [looper PRD 0004](0004-coin-and-jump.md) and [looper PRD 0005](0005-chord-follows-the-tilt.md) (Frederik asked for
  the three one after another); M3 by Frederik
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) ([The loop](0001-looper.md#the-loop): undo and clear at the release
  after 0.8 s, the red fill from 0.4 s; F4, F7; user story 4)
- Touches: `firmware/looper/looper.h` (`LOOPER_UNDO_MS`), `firmware/looper/looper.c` (its comment), `firmware/looper/loop.c`
  (`setup_lights`, the comments), `tools/test_looper.c`, `spec/looper/prds/0001-looper.md`, `spec/looper/docs/architecture.md`,
  `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

When you hold "A", the pads flash white at 0.4 s: setup is ready. At the same time, the pads start to fill with red.
At 0.8 s all pads are bright red, and the release undoes the last layer (looper PRD 0001).

- The red starts at the same time as the white flash, so you hardly see the flash.
- To you, the red ring comes at once after 0.4 s. This is very early.
- A hold to open a menu shows red too, before you tap the pad. The red is alarming: it looks as if the loop is about
  to go.

## Goal

1. At 0.4 s you see only a short white blink: now a pad opens its menu. No red.
2. Only after 0.8 s more (1.2 s in total) all pads turn red: now the release undoes (or, after a double tap, clears).

## Users

| User | Wants |
| --- | --- |
| Frederik | to open a menu without a red warning, and to see clearly when the release will undo |

## User stories

1. The loop plays. I hold "A". At 0.4 s the pads blink white once, then show the setup colors. I tap pad 3: the keys
   menu opens. I saw no red.
2. The loop plays. I hold "A" and wait. The pads blink white, then show the setup colors. At 1.2 s all pads turn red at
   once. I let go: the last layer goes, with the falling sound.
3. I hold "A" for 1 s and let go. Nothing happens: the pads were not red yet.
4. I double tap "A" and hold the second tap. At 1.2 s all pads turn red. I let go: the loop is clear (empty). Had I let
   go before the red, the loop would stop, as after a double tap.

## Scope

### In scope

- The time of undo and clear: the release after 1.2 s, not 0.8 s.
- The lights of the hold: the white blink at 0.4 s as today, the setup colors until 1.2 s, then all pads red.

### Out of scope

- The 0.4 s of the hold (a tap is shorter, a menu needs it) and the 0.4 s of the double tap.
- The menus, their colors and their pads.
- The sounds of undo and clear.
- Lights while the loop is empty (nothing to undo, no red, as today).

## How it works

- `LOOPER_UNDO_MS` goes from 800 to 1,200 ms. `looper_a_up` stays as it is: it undoes or clears when the hold was at
  least `LOOPER_UNDO_MS`.
- `setup_lights`: no red between 0.4 and 1.2 s. From 1.2 s, without a menu pad and with a loop, all 8 pads are red
  (255, 0, 0). The fill of one pad after the other goes.
- The white blink at 0.4 s stays as today (`READY_MS`, 250 ms, over the setup colors). Without the red it is the only
  change at 0.4 s, so you see it.
- A tap on a pad while "A" is held opens its menu at any time, as today: no red after that, and no undo or clear at
  the release.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | "A" held 0.4 s: the pads blink white once (250 ms) over the setup colors, as today. From then on a pad tap opens its menu. |
| F2 | From 0.4 s to 1.2 s the pads show the setup colors only: no red, no fill. |
| F3 | At 1.2 s, with a loop and without a menu pad, all 8 pads turn bright red at once and stay red until the release. |
| F4 | A release after 1.2 s without a menu pad undoes the last layer; after a double tap it clears the loop. A release from 0.4 s to 1.2 s does nothing; after a double tap the loop stops, as today. |
| F5 | A pad tap while "A" is held opens its menu at any time, as today: no red after it, no undo or clear at the release. |
| F6 | Host checks: `test_looper.c` checks that a hold released at 1,199 ms does nothing and at 1,200 ms undoes; the same for clear after a double tap (1,199 ms: the loop stops; 1,200 ms: empty). |
| F7 | `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F6 as failing host checks | they fail on the branch point |
| M2 | F1–F7 in `loop` and `looper` | the host checks pass, `make -C firmware/looper` and `make -C firmware/handpan` |
| M3 | Test 1 on the Orba with `loop`: the user stories | Frederik, by hand: the blink, no red when he opens a menu, red at 1.2 s, undo and clear; the holds in the log (kind 3 rows) |

## Built

On branch `feat/looper-prd-0004-0006`, after looper PRD 0004 and 0005.

- `looper.h`: `LOOPER_UNDO_MS` 1,200 (was 800). `looper_a_up` is unchanged.
- `loop.c`: `setup_lights` without the red fill. From 1.2 s, with a loop and without a menu pad, all 8 pads are red
  (255, 0, 0). The white blink at 0.4 s (250 ms) is as before.
- `tools/test_looper.c`: a hold released at 1,199 ms does nothing, at 1,200 ms it undoes; after a double tap 1,199 ms
  stops, 1,200 ms clears. The older checks hold "A" 1,300 ms for undo and clear (`UNDO_HOLD`).
- [Looper PRD 0001](0001-looper.md) (The loop, F4, F7) and [looper ADR 0001](../adrs/0001-tap-acts-at-the-press.md)
  name the new time.

Test 1 (`loop`, checked by Frederik on the Orba: "all as expected working fine"): 18 releases of "A";
holds of 0.78–1.86 s for the menus, one undo; no clear in the log (story 4 not tried, or not logged).

### Test checklist (image `loop`)

1. A loop plays. Hold "A": one white blink at 0.4 s, then the setup colors. Tap pad 3: the keys menu, no red.
2. Hold "A" without a pad: all pads red at 1.2 s. Let go: the last layer goes.
3. Hold "A" for about 1 s and let go: nothing happens.
4. Double tap "A" and hold the second tap: red at 1.2 s, let go: empty. Let go before the red: the loop stops.

## Decision records

Taken with Frederik:

- **Undo and clear at the release after 1.2 s** (was 0.8 s): 0.4 s for the menu, then 0.8 s more before the red.
- **No progress between 0.4 and 1.2 s.** The setup colors stay until 1.2 s, then all pads turn red at once. The other
  options: a red fill from 0.8 to 1.2 s, or a quiet fill (for example dim white) from 0.4 to 1.2 s, then red.
- **The white blink stays as it is** (proposal): 250 ms at 0.4 s. Today the red hides it; without the red it is
  visible.

## Risks

- **No sign of the time to the red.** Between 0.4 and 1.2 s nothing tells you how long to wait. If test 1 shows that
  undo feels slow or unsure, a quiet fill (the second option above) can come back.
- **The blink is short.** If 250 ms is too short to see in test 1, it gets longer.

## Open questions

None.
