# Looper PRD 0012: "A" counts only alone

- Status: done, checked by Frederik in daily use of `looper` (M3). M1 and M2 built on `feat/looper-prd-0012-a-alone`
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) (a tap on "A" acts at its press),
  [looper ADR 0001](../adrs/0001-tap-acts-at-the-press.md) (a note on the 60 ms)
- Touches: `firmware/looper/looper.c/h` (the gate: `looper_a_strike`, `looper_pad_strike`, `looper_a_due`; the close by
  the time of the strike), `firmware/looper/loop.c` (the gate in `touches()`, log kind 6), `tools/test_looper.c`,
  `tools/render_looper.c`, `tools/read_status.py`, `spec/looper/docs/architecture.md`, looper ADR 0001,
  `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

1. A strike on "A" acts at once. `touches()` in `firmware/looper/loop.c` calls `looper_a_down()` for each strike of
   "A" and does not look at the other pads.
2. A hand that plays the pads can touch "A" by accident (the palm, the side of a finger). Then the loop starts,
   closes, overdubs or stops when nobody wanted it.

## Goal

1. A tap on "A" counts only when no pad is struck at the same time (within 60 ms before or after it).
2. A pad that is held longer stays allowed: you can hold a chord with one hand and tap "A" with the other.

## Users

| User | Wants |
| --- | --- |
| Frederik | to play the pads hard and fast without a loop that starts or stops by accident |

## User stories

1. I strike pad 3 and my palm touches "A" at the same time. Pad 3 plays. The loop does not change.
2. I touch "A" by accident and strike pad 5 30 ms later. Pad 5 plays. The loop does not change.
3. I hold a keys chord on pad 4 and tap "A" with the other hand. The take closes, as today.
4. I tap "A" alone. It acts as today: the click, the green or red pads, on time.
5. I hold "A" until the white flash, then tap pad 6. The root menu opens, as today.

## Scope

### In scope

- All uses of a tap on "A": record, close, overdub, play, the double tap (stop), the long press (menus, clear of an
  instrument, full clear) and the tap that closes a menu.

### Out of scope

- The pads: a pad struck with "A" plays as today.
- The touch levels of "A" (`firmware/shared/touch.c`) and a filter of the palm by its signal.
- `firmware/handpan` (the handpan): "A" plays the Ding there, and a chord with "A" is a feature (PRD 0013).

## How it works

- "At the same time": the strike of a pad up to 60 ms before or after the strike of "A" (`A_ALONE_MS`, a first
  guess; the test log on the Orba sets it).
- A pad struck in that window cancels the whole touch of "A": no tap, no hold, no menu, no clear, and it does not
  count as the first tap of a double tap. "A" counts again at its next strike after its lift.
- A pad already on for more than 60 ms when "A" is struck does not cancel it (a held chord, user story 3).
- "A" waits 60 ms after its strike before it acts (or until its lift, if that comes sooner). The length of a closed
  take comes from the time of the strike, so it stays right. The rest acts at once: the click of a new take, the
  lights, an overdub start, a stop. A take closed after its end starts its second pass when "A" acts, so its first
  notes sound up to 60 ms later than before.
- The log (`log_add`) keeps a cancelled "A" as its own record, so a test shows how often it happens and the gap
  between "A" and the pad.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | A strike of "A" within 60 ms after the strike of a pad does nothing until the lift of "A". |
| F2 | A strike of a pad within 60 ms after the strike of "A" cancels that "A": the loop, the menus and the double-tap count do not change. |
| F3 | A strike of "A" with no pad struck within 60 ms acts as today, with the time of its strike. |
| F4 | A pad on for more than 60 ms when "A" is struck does not cancel "A". |
| F5 | A pad struck in the window plays as today. |
| F6 | The tap of "A" that closes a menu follows F1–F4 too. |
| F7 | The log keeps each cancelled "A" with the gap to the pad in ms. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F6 as failing host tests | they fail on `main` |
| M2 | F1–F7 | `make -C firmware/looper`, the 3 host checks, `make -C firmware/handpan` unchanged |
| M3 | Frederik plays `looper` in daily use | by feel: no loop change by accident, "A" alone still on time |

## Decision records

Taken with Frederik:

- **"At the same time" means strikes within about 60 ms.** A pad held longer does not block "A", so a held chord
  plus a tap of "A" still works. The stricter rule ("A" only with no pad on at all) was turned down.

Taken by Claude, for Frederik's review:

- **"A" waits 60 ms, it does not act and take back.** A take back (as for a hold today) would start the click or
  the red pads for a moment. The wait uses the time of the strike, so the loop stays on time.

## Open questions

1. Is 60 ms the right window? If an accidental "A" still gets through, or a real one is lost, the window changes;
   log kind 6 has the gaps, if Frederik ever runs `loop`.
