# PRD 0013: Chords with "A"

- Status: done, checked by Frederik on the Orba ("playing feels really good"), on
  `feat/prd-0013-chord-with-a`
- Owner: Frederik
- Changes: [PRD 0003](0003-handpan-with-9-notes.md), [The Ding and setup mode](0003-handpan-with-9-notes.md#the-ding-and-setup-mode)
  point 2 and F3 (when a pad opens setup mode)
- Touches: `firmware/handpan/controls.c`, `firmware/handpan/controls.h` (the header comment), `tools/test_controls.c`, PRD 0003

## Problem

A pad touched while "A" is held always opens setup mode. The pad plays no note and the Ding is choked. You cannot play
"A" and a pad together as a chord. The only chord that works is a pad first, then "A".

A finger that stays on "A" for 400 ms damps the Ding (PRD 0003, [The Ding and setup mode](0003-handpan-with-9-notes.md#the-ding-and-setup-mode)
point 3). At that time, "A" has no musical use any more.

## Goal

1. "A" and a pad touched together play both notes, in either order.
2. Hold "A", then tap a pad: setup mode opens, as before.

## Users

| User | Wants |
| --- | --- |
| Frederik | to play the Ding in chords with the pads, and still open the menus with "A" |

## User stories

1. I strike "A" and pad 3 together. Both notes ring.
2. I strike "A", and 100 ms later pad 5, with my finger still on "A". Both notes sound. No setup lights.
3. I hold "A" until the Ding is damped, then I tap pad 1. The drum menu opens, as before.
4. A menu is open. I tap "A" to close it, keep my finger on "A" and tap pad 2 at once. The bass menu opens, as before.
5. I hold "A" and press Vol+. The vibration goes up at once, as before.

## Scope

### In scope

- When a pad touch opens setup mode.

### Out of scope

- What a setting does, the pads of the menus, the dial and its steps, the lights.
- "A" + Vol+ or Vol−: they play no note, so they open setup mode at once, as before.
- The damp time (400 ms, `DAMP_MS` in `firmware/shared/touch.c`).
- A finger that stays on "A" after a chord: when you strike a pad after 400 ms, it opens setup mode.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | A pad touched while "A" is held opens setup mode only when one of these is true: the touch on "A" is damped (held for 400 ms or more); the touch on "A" closed an open setting; setup mode is already open (for example by "A" + Vol+). |
| F2 | Any other pad touch while "A" is held plays its note. The Ding is not choked. A turn of that finger is no dial. |
| F3 | Everything else stays as it is: the Ding starts at once on "A", "A" + Vol+ or Vol− changes the vibration, taps in an open setting pick without "A", a pad held before "A" plays with it. |
| F4 | `tools/test_controls.c` checks F1 and F2, and fails when they break. |
| F5 | PRD 0003 point 2 of [The Ding and setup mode](0003-handpan-with-9-notes.md#the-ding-and-setup-mode) and F3 point to this PRD. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F2 as failing checks in `tools/test_controls.c` | they fail on `main` |
| M2 | F1–F5 | the project's checks pass; `make -C firmware/handpan` builds |
| M3 | Frederik checks it on the Orba | by hand: user stories 1–5 |

## Decision records

Taken with Frederik:

- **Setup opens after the Ding is damped.** The damp of PRD 0003 already marks the time when "A" stops being a note.
  No new time, no new constant.
- **The touch on "A" that closes a setting opens setup mode at once.** It plays no Ding, so it can be in no chord. It
  keeps "close one menu, open the next" fast.
- **Not built: an "A" that played a chord never opens setup until it is lifted.** "A" is damped after 400 ms, so a
  late pad has no Ding to join. Built only when M3 shows it is needed.

## Open questions

1. Does 400 ms feel right as the hold before a menu opens? Frederik checks it in M3.

Answered (M3): 400 ms stays. Frederik: "playing feels really good and I can live with longer
navigation". An "A" that played a chord can still open setup after 400 ms; no change needed.

## Test session

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `orba` | M3 | User stories 1–5. Then open each menu once with "A" held: drums, bass, ambience, sound, scale, root (and dial it), tempo, room | Do the chords with "A" ring? Does every menu open as before? Does the hold before the menu feel too long? **Done:** Frederik: "that's better. playing feels really good and I can live with longer navigation" |
