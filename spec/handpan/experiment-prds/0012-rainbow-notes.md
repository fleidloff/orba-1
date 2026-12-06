# Experiment PRD 0012: Rainbow notes

- Status: parked. Was PRD 0026. Built and played in test 1: the colors looked even, but a changing
  color makes it harder to tell play mode from a menu. Frederik: "more confusing than it adds flavour". The code was
  not kept (the branch had no commit); "Built" below has all of it. In its place (Frederik, on
  `feat/warm-strike-colors`): a played pad lights amber (255, 160, 0), not purple, the hand drum bass stroke purple
  (190, 20, 230), not blue, and the tone stroke amber too, not green. Done, checked by
  Frederik on the Orba: "perfect"
- Owner: Frederik
- Touches: `firmware/handpan/play.c` (the hue of each lamp, the hue that moves with each note), `firmware/handpan/controls.c` and
  `controls.h` (the hue to RGB, next to `controls_root_light`), `tools/test_controls.c` (the check),
  `docs/manual.md` (the color of a played pad)

## Problem

A played pad always lights in the same purple (about 150, 0, 255 at a hard strike) and fades back to the warm glow
(`lights()` in `firmware/handpan/play.c`). The color does not change while you play. It gives nothing to look at in a long,
calm session.

## Goal

1. Each note I play lights its pad in a color a little different from the note before. Over about 60 notes the
   colors go once around the rainbow. The Orba becomes a slow, meditative rainbow instrument.
2. A lit pad keeps its color while it fades. Only the next note gets the next color.
3. The warm glow of the pads I do not play stays as it is.

## Users

| User | Wants |
| --- | --- |
| Frederik | a calm color drift while he plays, that does not hide any information the lights give today |

## User stories

1. I play a slow melody. Each note lights its pad in a color a little after the color of the note before. Two notes
   in a row look almost the same; after about 10 notes I see that the color moved.
2. I play for some minutes. The played pads go through blue, purple, red, orange, yellow, green and back to blue.
3. A pad fades back to the warm glow in the color it got at its strike. A second strike of the same pad lights it in
   the new color.
4. A hard strike is brighter than a soft one, as today. Each color looks about as bright as the others.
5. The pads I do not play keep the warm glow that pulses lightly with the clock.
6. I switch to a hand drum. The strokes still light blue, green and white (PRD 0018). I switch back, and the rainbow
   goes on where it was.

## Scope

### In scope

- The color of a played pad in handpan mode, for all handpan sounds and all scales (also chromatic mode).
- The pads of the power-on intro: they use the start color.

### Out of scope

- The warm glow of the pads not played, and its pulse with the clock.
- The drum stroke colors (PRD 0018), the white flash when setup is ready (PRD 0017), the octave flash on a tilt
  (PRD 0014), the dim red of pad 8 at low battery, the menus, the gauges.
- A color for each note or pitch (the color follows the order of the notes, not the note).
- A setting to turn the rainbow off, or to change its speed.
- Saving the color over a power cycle.

## How it works

- A hue for the next note goes around a circle of 360°. Each played note moves it 6° (360° / 60 notes).
- At a strike, the pad's lamp takes the current hue, then the hue moves on. Each strike of a chord moves it too, so
  the pads of a chord are 6° apart.
- The lamp mixes from the warm glow to its hue by the glow (`0.3 + 0.7 · strength` at the strike, then the fade of
  today), in place of the fixed purple.
- At power-on the hue starts at today's purple, so the first notes look as they do today.
- RGB LEDs look much brighter in yellow and green than in blue at the same values. The hue to RGB scales each color to
  the same brightness by eye, tuned on the Orba (M3).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Each played handpan note moves the hue by 6°: 60 notes are one round. |
| F2 | A struck pad keeps the hue it got at its strike until its glow has faded. A new strike of the pad gives it the current hue. |
| F3 | The light of a played pad mixes from the warm glow to its hue by the glow, as the purple does today. A pad that is not played shows the warm glow of today, bit for bit. |
| F4 | At power-on the hue is today's purple. The intro uses it. |
| F5 | All hues at the same glow look about as bright as each other on the Orba (Frederik, by eye). |
| F6 | The drum strokes, the ready flash, the octave flash, the low battery red, the menus and the gauges do not change. In drum mode the hue does not move. |
| F7 | `tools/test_controls.c` checks F1 (60 steps = one round) and that each hue gives the computed brightness within 10 %. The check fails on `main`. |
| F8 | `docs/manual.md`: a played pad lights in a color that moves a little with each note, once around the rainbow in about 60 notes. |
| F9 | `orba` and `play` fit the 64 KB of flash. The audio load does not change (the lights run in the main loop). |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F7: the check in `tools/test_controls.c` | it fails on `main` |
| M2 | F1–F4, F6, F8 | the project's checks pass; the size of `orba` and `play` (F9) |
| M3 | Frederik plays about 60 notes with `play.bin` and looks at a full round; the brightness of each color is tuned (F5) | by eye. Read the status, then flash `build/fw/orba.bin` back (the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) |
| M4 | Frederik plays the user stories, also with a hand drum and the band | by hand |

## Decision records

Taken with Frederik:

- **60 notes a round.** From gut feeling, between 70 (calm, hardly visible from note to note) and 30 (each step
  visible).
- **Only the played pads change color.** The warm glow of the pads not played stays.

- **Red stays in the rainbow.** A played pad is bright and fades; the low battery red is dim and steady.
- **Each strike moves the hue,** also in a chord (6° between the pads of a chord is hardly visible).

## Built

On branch `feat/prd-0026-rainbow-notes`, by Claude. Not committed; the branch is deleted. To build it
again:

- `controls_note_light(step, rgb)`: `x = step % 60 * 7`, `i = x / 60`, `f = x % 60`, each channel
  `(color[i] * (60 - f) + color[i + 1] * f) / 60`, with the colors (150, 0, 255), (249, 19, 58), (201, 71, 0),
  (132, 113, 0), (0, 179, 33), (0, 133, 148), (0, 95, 242), (150, 0, 255).
- `play.c`, `lights()`: each channel `(warm + (c - warm) · glow) · beat + white`, warm = (30, 18, 6), in place of the
  fixed purple.

- `controls_note_light()` in `firmware/handpan/controls.c`: 7 colors around the circle (purple, red, orange, yellow, green,
  cyan, blue), mixed linearly over 60 steps. Each color has the same brightness in the model of the check
  (0.3 R + 0.5 G + 0.2 B, the level of today's purple). The model is a guess; M3 tunes the colors by eye.
- `firmware/handpan/play.c`: each lamp keeps its step; a strike outside drum mode gives the lamp the next step.
- M1: the check in `tools/test_controls.c` does not build on `main` (no `controls_note_light`). Now it passes: step 0
  is (150, 0, 255), step 60 = step 0, the worst step is 1.0 % off the brightness of purple, a step changes a channel
  by 23 at most (purple to red: the blue falls fast), the round goes through red, green and blue.
- M2: all 14 host checks pass (`render_sample` not run: it rewrites the README sample). F9: `orba` 52,104 bytes
  (+208), `play` 52,560 (+156), of 64 KB. Not measured on the Orba yet. Next: M3 with `play.bin`.

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` | M3, M4, F5 | Handpan sound, band off. Play about 60 slow single notes on all pads and watch a full round. Then chords, a fast run, the band on (drums 4, bass 4). Then a hand drum on pad 4, some strokes, back to the handpan. End with both volume buttons (2 s), run `read_status.py`, then flash `build/fw/orba.bin` back | the status: no fault; Frederik: which colors look too bright or too dim against purple (yellow?), the speed of the round, the colors with a hand drum and the band. **Result:** 77 s, ended by the buttons; no fault, no restart, no audio or touch error; 274 touches, all 8 pads; `isr_max_cycles` 74,485 (25.9 %). The band did not run (`debug[19]` 766 cycles). Frederik: the colors looked fine, but "it's harder to tell whether you are on the main or in a sub menu"; it is "more confusing than it adds flavour". Parked |
