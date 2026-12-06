# PRD 0009: Pad layout without a play button

- Status: done, checked by Frederik on the Orba (M3: "all works fine")
- Owner: Frederik
- Changes: the setup pads, the band start and the panic stop of [PRD 0003](0003-handpan-with-9-notes.md#setup-mode-a-held);
  the pad numbers of the menu toggles in [PRD 0006](0006-menu-entry-toggles.md); the band start of
  [PRD 0005](0005-band-variations.md) (the 8 bars count from the band start); the pad of the ambience menu, the
  panic stop and the power-on of the ambience in [PRD 0008](0008-drones.md) (user story 7)
- After: [PRD 0008](0008-drones.md) (drones). The ambience menu moves to pad 3 with its drones.
- Before: [PRD 0007](0007-handpan-sounds.md). It needs the free pad 4.
- Touches: `firmware/handpan/controls.c`, `firmware/handpan/controls.h`, `firmware/handpan/play.c` (setup lights, the band), `tools/test_controls.c`,
  [PRD 0003](0003-handpan-with-9-notes.md) (setup table, band start, panic stop, lights, dial steps, user stories)

## Problem

To hear the band, you need two steps: turn the drums or the bass on, then start the band on pad 5. Drums on with the
band stopped is silent. That is a state you cannot hear, and it is easy to forget which step is missing.

Setup mode has no free pad. PRD 0007 needs one for the sound menu.

At power-on the ambience comes back on and fades in by itself. The band does not. The Orba should always start quiet.

## Goal

1. Drums or bass on: the band plays. Both off: the band is silent. No play button.
2. Pad 4 is free for the sound menu of PRD 0007.
3. All other settings stay as they are. Only their pads move.
4. The Orba always starts quiet: no band, no ambience. It remembers what you picked.

## Users

| User | Wants |
| --- | --- |
| Frederik | one tap to start the band; a free pad for the handpan sounds |

## User stories

1. The Orba is quiet. I hold "A" and tap pad 1. The drums start at once with their last pattern; my tap is beat 1.
2. The drums play. I hold "A" and tap pad 2. The bass joins in the running bar. The drums do not restart.
3. Drums and bass play. I hold "A" and tap pad 1, then "A" and pad 2. The band is silent. The lights still pulse with
   the tempo.
4. I tap the tempo on pad 7 to match my playing. On the next beat I hold "A" and tap pad 1. The drums start on my beat.
5. I hold "A" and tap pad 3. The ambience fades in, as pad 6 did before.
6. I hold "A" and tap pad 5. The scale menu opens. I hold "A" and tap pad 6: the root goes up one semitone.
7. I hold "A" and tap pad 4. Nothing happens.
8. The drums play. I turn the Orba off and on. It starts quiet. "A" + pad 1 brings back my last drum pattern.
9. Night plays. I turn the Orba off and on. It starts quiet. "A" + pad 3 fades the night in again.

## Scope

### In scope

- The new layout of [Layout](#layout).
- The band plays while the drums or the bass are on. The play button goes.
- The panic stop goes.
- The setup lights for the new layout.
- Drums, bass and ambience come back off at power-on. Their picks stay.

### Out of scope

- What a setting does. The menus, the toggles (PRD 0006), the dials and their steps stay as they are.
- The sound menu on pad 4: PRD 0007.
- What the ambience menu holds. It moves to pad 3 as PRD 0008 leaves it: drones and ambiences.
- The note layout in play mode. It does not change.
- New labels on the pads. The printed labels (DRUM, BASS, CHORD, LEAD, PLAY, REC, BPM, OCT) no longer match pads 3,
  5 and 6.

## Layout

| Pad | Label | Before | After |
| --- | --- | --- | --- |
| 1 | DRUM | drum menu | drum menu, no change |
| 2 | BASS | bass menu | bass menu, no change |
| 3 | CHORD | scale menu | ambience menu |
| 4 | LEAD | root (tap +1, dial) | nothing (the sound menu of PRD 0007) |
| 5 | PLAY | band start and stop; double tap: panic stop | scale menu |
| 6 | REC | ambience menu | root (tap +1, dial) |
| 7 | BPM | tempo | tempo, no change |
| 8 | OCT | room | room, no change |

## How it works

- **The band plays while the drums or the bass are on.** There is no band state of its own: band = drums on or bass
  on.
- **Band start.** When the drums or the bass turn on while both were off, the band starts at once. The lift of that
  tap is beat 1: the clock restarts there, as with pad 5 before. This counts for every tap that turns them on: the
  tap that opens the menu (PRD 0006) and a pick in the open menu. The 8 bars of PRD 0005 count from here.
- **Join.** When one part plays and the other turns on, it joins in the running bar. The clock does not restart.
- **Stop.** When the last part turns off, the band is silent. The clock keeps counting silently, as before.
- **Power-on.** Drums and bass come back off; their last patterns stay. The ambience comes back off too; its last
  pick (drone or ambience) stays. The Orba always starts quiet: nothing starts by itself. All other settings come
  back as before.
- **Pad 4** does nothing in setup mode. A touch on it with "A" held still chokes the Ding, as every pad does.
- **The root and the tempo** close on a tap on "A" or after 4 s without a touch, as before. The extra close on pad 5
  goes.
- **Saved.** The saved layout does not change. `drums`, `bass` and `ambience` stay in it, but the restore
  sets them off.
- **Tempo preview.** The click still plays while the tempo is open, also with the band silent.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | "A" + pad 3 opens the ambience menu, "A" + pad 5 the scale menu, "A" + pad 6 the root. They work as on their old pads: the menu picks, the toggle of PRD 0006, the root tap (+1 semitone) and the root dial, also turning from pad 6 with "A" held. |
| F2 | Pads 1, 2, 7 and 8 do not change. |
| F3 | "A" + pad 4 does nothing. It still opens setup mode and chokes the Ding. |
| F4 | The band plays while the drums or the bass are on, and is silent while both are off. No play button. |
| F5 | A tap that turns the drums or the bass on while both are off restarts the clock: its lift is beat 1. |
| F6 | A part that turns on while the other plays joins without a clock restart. |
| F7 | No panic stop. |
| F8 | At power-on the drums, the bass and the ambience are off, with their last patterns and their last pick. The saved layout and its version do not change. |
| F9 | Setup mode overview: pad 1 and pad 2 green and pulsing with the clock while on (they take over the pulse of pad 5), dim red while off; pad 3 dim white (the ambience light of pad 6 before); pad 4 dark; pad 5 the color of the scale; pad 6 bright when the root is not D; pads 7 and 8 as before. |
| F10 | The menu and gauge lights of PRD 0003 stay; only the pad that opens them changes. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F8 as checks in `tools/test_controls.c` (the user stories above); the pad 5 and panic checks of PRD 0003 change | the new checks fail on `main` |
| M2 | F1–F10 in the firmware; PRD 0003, PRD 0006 and the code comments updated | the project's checks pass |
| M3 | Frederik plays the user stories on the Orba | by hand. Flash `build/fw/orba.bin` (no `enter_dfu`; the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) |

### Built

- M1: `tools/test_controls.c` checks user stories 1–9 and F1–F8; 42 of its checks fail on the `controls.c` of `main`,
  all pass on the branch.
- M2: `controls.c` keeps the pad as the number of the open setting (2 ambience, 4 scale, 5 root);
  `controls_show_of` gives its lights to `play.c`. `ctl.band`, `DO_PANIC`, `SHOW_BAND` and `SHOW_PANIC` are gone.
  A pick that turns the drums or the bass on while both are off sets `ctl.beat_ms` to its lift; `play.c` restarts the
  band there (`band()`, as for the old pad 5). `controls_restore` sets the drums, the bass and the ambience off;
  `play.c` no longer fades the ambience in at power-on. The saved layout stays at version 2. F9 as proposed: pads 1
  and 2 pulse with the clock while on (open question 2).
- PRD 0003 (goals, user stories 8 and 10–12, setup table and item 5, lights, dial steps, band start, ambience, room,
  F4, decisions), PRD 0005 (band start), PRD 0006 and PRD 0008 (a "changed by" note) and architecture.md are updated.

## Decision records

Taken with Frederik:

- **No play button. Drums or bass on is the band.** One tap starts the band. No silent "on" state. It replaces the
  band start on pad 5 of PRD 0003.
- **Start quiet at power-on.** Drums, bass and ambience come back off; the picks stay (Frederik). The rule of PRD
  0003 (the band never starts by itself) now holds for the ambience too. It replaces user story 7 of PRD 0008 (the
  drone fades in again).
- **No panic stop.** "A" + pad 1 and "A" + pad 2 turn the band off. Pad 5 is the scale menu now.
- **The new layout** (Frederik): ambience on pad 3, pad 4 free, scale on pad 5, root on pad 6.
- **After PRD 0008, before PRD 0007** (Frederik). PRD 0008 is almost built on the old pads. PRD 0007 needs pad 4.

## Open questions

1. The printed labels no longer match pads 3, 5 and 6. Is that fine, or do we want stickers?
2. F9: pads 1 and 2 pulse with the clock while on (proposal). Or keep them steady green, as before?
