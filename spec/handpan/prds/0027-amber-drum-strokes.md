# PRD 0027: Amber hand drum strokes

- Status: done, checked by Frederik on the Orba ("perfect"), on `feat/prd-0027-amber-drum-strokes`
  (`orba` 55,012 bytes of 64 KB, as before)
- Owner: Frederik
- Changes: [PRD 0018](0018-hand-drums.md) F10 (the bass stroke light), the colors of
  [experiment PRD 0012](../experiment-prds/0012-rainbow-notes.md)
- Touches: `firmware/handpan/play.c` (`drum_color` in `lights()`), `docs/manual.md` (the hand drum table)

## Problem

A hand drum stroke lights its pads for 150 ms (`lights()` in `firmware/handpan/play.c`). The 3 strokes have 3 colors:

| Stroke | Pads | Color today |
| --- | --- | --- |
| Bass | all 8 | purple (190, 20, 230), muted (95, 10, 115) |
| Tone | the touched pads | amber (255, 160, 0), muted (128, 80, 0) |
| Slap | the touched pads | white (255, 255, 255), muted (128, 128, 128) |

The purple bass flash on all 8 pads is too much. It is the only purple in play mode. A played handpan note and a
drum tone light amber.

## Goal

1. A bass stroke lights in the same amber as a played note and a tone. Only the slap at the rim stays white.

## Users

| User | Wants |
| --- | --- |
| Frederik | calm lights while he plays a hand drum, in the same color as his other lead sounds |

## User stories

1. I play the djembe. I put a flat hand over the centre. All 8 pads flash amber, not purple.
2. I touch "A". All 8 pads flash amber.
3. I play a tone with my fingers. The touched pads flash amber, as today.
4. I slap at the rim. The touched pads flash white, as today.
5. I mute a bass stroke. All 8 pads flash amber at half brightness.

## Scope

### In scope

- The color of the bass stroke, open and muted, on both hand drums (djembe, conga).

### Out of scope

- The tone and the slap colors (no change).
- Which pads a stroke lights: the bass still lights all 8 (Frederik).
- The brightness and the 150 ms of the flash.
- The other purples: the room gauge (blue to purple), the octave flash on a tilt (magenta).
- 8-bit mode and the handpan sounds.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | An open bass stroke lights all 8 pads amber (255, 160, 0), the tone's color. |
| F2 | A muted bass stroke lights all 8 pads amber at half (128, 80, 0), the muted tone's color. |
| F3 | The tone and the slap light as today, bit for bit. |
| F4 | `docs/manual.md`: the hand drum table says "amber on all pads" for the bass. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F4 | `make -C firmware/handpan` and the project's host checks pass |
| M2 | Frederik plays the djembe and the conga with `orba`: bass, tone, slap, open and muted | by eye on the Orba; the way back is stock 0.15.13 ([hardware.md](../../hardware/hardware.md#development-loop)) |

No failing test first: the change is 2 color values in a table, and no host check covers `lights()`.

## Decision records

Taken with Frederik:

- **The bass stays on all 8 pads at full brightness; only the color changes.** A touch on "A" has no LED under it,
  so the bass needs the whole ring to be seen. Half brightness and the touched pads only were the other options.

## Open questions

None.
