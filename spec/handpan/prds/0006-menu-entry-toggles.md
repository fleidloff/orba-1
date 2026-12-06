# PRD 0006: Opening a menu turns its sound on or off

- Status: done, checked by Frederik on the Orba
- Owner: Frederik
- Changes: the drum, bass and ambience menus of [PRD 0003](0003-handpan-with-9-notes.md#setup-mode-a-held)
  ("A" + pad 1, 2 or 6 opens the menu and changes nothing)
- Touches: `firmware/handpan/controls.c`, `firmware/handpan/controls.h` (comment), `firmware/handpan/play.c` (comment),
  `tools/test_controls.c`, [PRD 0003](0003-handpan-with-9-notes.md) (setup table, user story 10)
- Changed by: [PRD 0009](0009-pad-layout-without-play.md): the ambience menu is on pad 3, the scale menu on pad 5,
  and there is no band start of its own: the drums or the bass on is the band. The pad numbers below are from before.

## Problem

"A" + a tap on pad 1 (drums), pad 2 (bass) or pad 6 (ambience) opens the menu and changes nothing. You open a menu
because you want a change: the sound off, or another version. Today, "off" needs a second tap, and you must first
find the lit pad.

## Goal

1. Opening the drum, bass or ambience menu turns that sound off when it plays, and on when it is off.
2. While the menu is open, a tap on pad k still picks version k and turns it on.

## Users

| User | Wants |
| --- | --- |
| Frederik | one tap to stop the drums, the bass or the ambience; one more tap to get another version |

## User stories

1. The bass plays pattern 3. I hold "A" and tap pad 2. The bass stops. I tap pad 5 (still in the menu). The bass
   plays pattern 5.
2. The bass plays pattern 3. I hold "A" and tap pad 2. The bass stops. I tap "A" (the menu closes). The bass stays
   off.
3. The drums are off; their last pattern was 4. I hold "A" and tap pad 1. The drums turn on with pattern 4. I tap
   pad 4 (the lit one). The drums turn off again.
4. Rain plays. I hold "A" and tap pad 6. The rain fades out. I tap pad 4. The ocean fades in.

## Scope

### In scope

- The tap that opens the drum menu (pad 1), the bass menu (pad 2) or the ambience menu (pad 6) toggles that sound:
  on to off, off to on with its last pattern (last ambience).

### Out of scope

- The scale menu (pad 3). A scale is never off, so there is nothing to toggle.
- The room (pad 8). The tap that opens it already turns it on (PRD 0003, M9). No change.
- Taps inside an open menu. They stay as today: pad k picks version k and turns it on; the lit one turns it off.
- The band (pad 5). The drums and the bass sound only while the band plays, as today. A toggle with the band stopped
  changes the setting, and you hear it when the band starts.

## How it works

- The toggle comes on the lift of the tap that opens the menu, like every setup tap. It sends the same action as a
  pick: `DO_PATTERN` for the drums and the bass, `DO_AMBIENCE` for the ambience (a fade, no click).
- Only the tap that opens the menu toggles. With "A" still held and the menu open, a tap on pad 1, 2 or 6 is a pick
  (pattern 1, 2 or 6), as today.
- A touch on "A" closes an open menu (PRD 0003). So after "A" was released, "A" + the pad again always opens the
  menu again and toggles again.
- The lights show the new state at once, with the lights of PRD 0003: all pads dim and the version that plays bright;
  off: all dim.
- The setting is saved like any other change (PRD 0003, F9). The saved layout does not change.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | "A" + a tap on pad 1 opens the drum menu and toggles the drums: on to off, off to on with the last drum pattern. |
| F2 | "A" + a tap on pad 2 opens the bass menu and toggles the bass the same way. |
| F3 | "A" + a tap on pad 6 opens the ambience menu and toggles the ambience: on fades out, off fades in the last ambience. |
| F4 | Inside an open menu, taps work as in PRD 0003: pad k picks version k and turns it on; a tap on the lit one turns it off. |
| F5 | The scale menu, the root, the tempo, the room and the band do not change. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F5 as checks in `tools/test_controls.c` (the user stories above) | they fail on `main` **Done:** 9 checks failed on `main` |
| M2 | F1–F5 in `firmware/handpan/controls.c`; PRD 0003 and the code comments updated | `test_controls` and the other project checks pass **Done:** the firmware builds; the 9 host checks pass. Three old checks of PRD 0003 ("opening changes nothing") now check the toggle |
| M3 | Frederik plays the user stories on the Orba | by hand. Flash `build/fw/orba.bin` (it has no `enter_dfu`; the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) and play user stories 1–4 |

## Decision records

Taken with Frederik:

- **Opening the menu toggles the sound.** You open a menu to change something: off, or another version. One tap now
  stops the sound, and a tap on pad k still picks version k. It replaces "opening a menu changes nothing" (PRD 0003,
  M7 and M8).
- **Off to on brings back the last pattern (the last ambience).** One tap brings back what you had. The other choice
  was that opening only turns off, and off stays off until you pick a pad.

## Open questions

None.
