# PRD 0028: A simpler handpan: no chromatic mode, no 8-bit

- Status: done, checked by Frederik on the Orba ("all works"), on `feat/prd-0028-simpler-handpan`
- Owner: Frederik
- Changes: [PRD 0023](0023-chromatic-mode.md) (chromatic mode goes), [PRD 0026](0026-8-bit-mode.md) (8-bit mode
  goes), [PRD 0003](0003-handpan-with-9-notes.md) (Scales: a new scale 8), [PRD 0018](0018-hand-drums.md) (the cajón
  hand drum comes back on pad 8), [PRD 0021](0021-bass-with-a-hand-drum.md) (no special steps on scale 8),
  [PRD 0024](0024-rain-stick-follows-the-tilt.md) (the rain stick on all 8 scales)
- Touches: `firmware/handpan/chromatic.c` and `chromatic.h` (go), `firmware/handpan/chip.c` and `chip.h` (go), `firmware/handpan/handpan.c`
  and `handpan.h` (scale 8, no `handpan_flat`, no `HANDPAN_CHIP`), `firmware/handpan/drums.c` (the cajón in `hand_defs`, no
  chip voices for the band), `firmware/handpan/bass.c` (no 8-bit bass, no steps 1 2 4 5 on scale 8), `firmware/handpan/rainstick.c`
  and `rainstick.h` (no sparkle, no `rain.off` on scale 8), `firmware/handpan/ambience.c` and `ambience.h` (no lo-fi),
  `firmware/handpan/play.c` (routing, the coin and the jump, the tilt octave, the menu colors, the scale colors, the log),
  `firmware/handpan/controls.c` (Kurd as the first scale of a new Orba),
  `firmware/handpan/Makefile`, `tools/render_chip.c`, `tools/render_chromatic.c` and `tools/chromatic_data.h` (go),
  `tools/render_handpan.c`, `tools/render_drums.c`, `tools/render_rainstick.c`, `tools/render_ambience.c`,
  `tools/render_handdrum.c`, `tools/render_sample.c`, `tools/test_controls.c`, `README.md`, `docs/manual.md`,
  `docs/development.md`, `spec/handpan/docs/architecture.md`, PRD 0003 (Scales), PRD 0023 and 0026 (status), `CLAUDE.md`

## Problem

The handpan firmware (`orba`) has two modes that are not a handpan:

- Chromatic mode on scale 8 (PRD 0023): a lead instrument with an inner zone for flats and a tilt for the octave.
  It turns off the rain stick on scale 8, because a tilt had two meanings.
- 8-bit mode on sound 8 of pad 4 (PRD 0026): a pulse lead, an 8-bit band, a coin, a jump, a sparkle rain stick, a
  lo-fi ambience. It took the slot of the cajón hand drum.

Since looper PRD 0001 the looper (`firmware/looper`) is the instrument for leads and 8-bit sounds. It has its own copies of
`chip.c` and `chromatic.c`. In `orba` the two modes are now extra code, extra menu entries and extra rules for a
player to learn.

## Goal

1. `orba` is a handpan again: 8 handpan scales, 5 handpan sounds and 3 hand drums.
2. Scale 8 is a handpan scale that adds a mood the other 7 do not have.
3. Sound 8 on pad 4 is the cajón hand drum again. With it, the band and the bass play as with the djembe and the
   conga.
4. The scale menu goes from bright to dark: Mixolydian on pad 1, Hijaz on pad 8.

## Users

| User | Wants |
| --- | --- |
| Frederik | a calm handpan with drums, bass and ambience, without lead modes he now plays on the looper |

## User stories

1. I hold "A", tap pad 5 and tap pad 1. The pads play Mixolydian as a handpan: the Ding on "A", the tonefields
   from the fifth up, in the zig-zag. A strike near the centre of a pad plays the same note as at the edge.
2. I tap pads 1 to 8 in the scale menu, one after the other. Each scale is a little darker than the one before.
3. On Mixolydian I tilt the Orba. The octave does not change. I turn the Orba over: the rain stick plays, as on
   every scale.
4. I hold "A" and tap pad 4: pads 6, 7 and 8 glow wood brown. I tap pad 8: a soft cajón tone. I drum on the whole
   top: bass, tone and slap, as with the djembe.
5. With the cajón picked, I turn on the drums and the bass. The band plays its acoustic patterns. The bass plays low
   roots and high notes and walks through the scale every 2 bars, as with the djembe and the conga.
6. With the cajón picked, a knock on the side is the shell without a Ding, a knock from below is the tak. No coin, no
   jump.
7. The ambience sounds the same with every sound: no lo-fi version.
8. My Orba had 8-bit picked before the update. After the update it starts with the cajón. It had a scale picked: it
   starts with the scale that now has that number, once; I pick mine again.
9. A new Orba starts with Kurd, as before.

## Scope

### In scope

- Remove chromatic mode and all 8-bit code from `firmware/handpan` and its host tools.
- Mixolydian in place of chromatic, and the 8 scales in a new order, bright to dark.
- The cajón hand drum back in `hand_defs`, as before 8-bit (commit `781f3fa^`).
- The docs and the host checks follow.

### Out of scope

- `firmware/looper` and `spec/looper/`: the looper keeps its own `chip.c` and `chromatic.c`. No change there.
- Link-time optimization ([ADR 0010](../adrs/0010-link-time-optimization-for-the-main-loop.md)): it came with
  chromatic mode, but it stays. It frees flash and the looper uses it too.
- A use for the free flash.
- A new sound for the freed tilt on scale 8.

## Scale 8

The 8 tonefields go up the scale from the fifth above the Ding, as on scales 1–7 (PRD 0003, Scales). The notes are
for the root D.

| Candidate | Steps from the Ding | Notes 1–8 in D | Next to | Bass walk roots (PRD 0021, F4) |
| --- | --- | --- | --- | --- |
| **Mixolydian (proposal)** | 1 2 3 4 5 6 ♭7 | A3 B3 C4 D4 E4 F♯4 G4 A4 | Dorian (F♯ for F) | D, E, G, A, B, C |
| Phrygian (before PRD 0023) | 1 ♭2 ♭3 4 5 ♭6 ♭7 | A3 B♭3 C4 D4 E♭4 F4 G4 A4 | Kurd (E♭ for E), Hijaz (F for F♯) | D, D#, F, G, A#, C |
| Major (Ionian) | 1 2 3 4 5 6 7 | A3 B3 C♯4 D4 E4 F♯4 G4 A4 | Mixolydian (C♯ for C) | D, E, F#, G, A, B |

Why Mixolydian:

- All 7 other scales are minor or exotic. Since PRD 0003 the list has "no major scale"; chromatic mode was the only
  way to play major. Without it, a major scale is the one mood that is missing.
- Mixolydian is a major scale with a flat seventh. It is warm and open, not as bright as Ionian. Handpan makers
  build it often.
- Phrygian is the cheapest choice (it was there before), but it adds almost nothing: it differs from Kurd and from
  Hijaz by one tonefield each.
- The cost is the same for each candidate: one line in the scale table.

## The new order

Bright to dark, by the steps from the Ding: a major third first, then minor scales with more flat steps, the
pentatonic scales with a ♭6, then the scales with a ♭2.

| Pad | Today | New | Steps from the Ding |
| --- | --- | --- | --- |
| 1 | Kurd | Mixolydian | 1 2 3 4 5 6 ♭7 |
| 2 | Celtic minor | Dorian | 1 2 ♭3 4 5 6 ♭7 |
| 3 | Dorian | Celtic minor | 1 2 ♭3 4 5 ♭7 |
| 4 | Equinox | Kurd | 1 2 ♭3 4 5 ♭6 ♭7 |
| 5 | Akebono | Equinox | 1 2 ♭3 5 ♭6 ♭7 |
| 6 | In | Akebono | 1 2 ♭3 5 ♭6 |
| 7 | Hijaz | In | 1 ♭2 4 5 ♭6 |
| 8 | Chromatic | Hijaz | 1 ♭2 3 4 5 ♭6 ♭7 |

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Mixolydian (1 2 3 4 5 6 ♭7) takes the place of chromatic. The Ding is the root, the tonefields go up from the fifth, as on the other scales. |
| F13 | The scale menu has the order of [The new order](#the-new-order): pad k picks scale k of that table. The saved settings keep their format: a saved scale number opens the scale that now has that number (no migration). |
| F14 | A new Orba (no saved settings) starts with Kurd (scale 4), as it starts with Kurd today. |
| F15 | Each scale keeps its color; Mixolydian takes yellow from chromatic. Pads 1–8 of the scale menu: yellow, teal, green, orange, blue, pink, violet, red. |
| F2 | Chromatic mode goes: no inner zone, no tilt octave, no octave flash, no zone or tilt in the log of `play`. `firmware/handpan/chromatic.c`, `chromatic.h` and `handpan_flat` go. The Ding is a fourth below the root only in chromatic mode, so that rule goes too. |
| F3 | The rain stick plays on all 8 scales, with the tilt model of PRD 0024 (no `rain.off` on scale 8). |
| F4 | The band on Mixolydian follows the rules of the other scales: the bass patterns of PRD 0003 and, with a hand drum, the usable roots of PRD 0021 (F4) from the scale mask. The special steps 1 2 4 5 and the bass root that follows a played note on beat 1 or 3 (PRD 0023, F6) go. |
| F5 | Pad 8 of the sound menu picks the cajón hand drum, with its bass, tone and slap as in `hand_defs` before 8-bit (`781f3fa^`). It glows wood brown, as pads 6 and 7. A saved `ctl.sound` of 7 means the cajón again: no migration. A new pick plays a soft cajón tone. Its stroke lights follow PRD 0027: amber, the slap white. |
| F6 | With the cajón picked, everything works as with the djembe and the conga: the acoustic band, the bass of PRD 0021 (low roots, high notes, the walk every 2 bars, in the room), the hand drum in the room, the side knock without the Ding, the tak from below. |
| F7 | 8-bit goes completely: `firmware/handpan/chip.c` and `chip.h`, the chip voices of the band's drums and of the bass, the coin, the jump, the sparkle rain stick, the lo-fi ambience, the pale green menu color, `tools/render_chip.c`, `-DSPARK_TRACE` and its check in `render_rainstick`. No code in `firmware/handpan` or `tools/` names `chip` or `chromatic` afterwards, except the tools of `firmware/looper`. |
| F8 | Nothing else changes. The WAVs of `render_handpan` (the 7 scales that stay, sounds 1–5; by scale, not by number), `render_drums` (the band with a handpan sound, the djembe and the conga), `render_ambience`, `render_room` and `render_rainstick` (the rain) are byte for byte as on `main`. The cajón WAVs of `render_handdrum` are byte for byte as at `781f3fa^`, or the PRD names why not. |
| F9 | Flash: `orba` and `play` build and get smaller. The PRD records the bytes freed. ADR 0010 (LTO) stays. |
| F10 | Audio load: the busy case with the cajón stays under 40 % (ADR 0007). It was 36.1 % in PRD 0018; this PRD adds no work to the audio interrupt. |
| F11 | Host checks: `render_handpan` has the new order and Mixolydian in its table and a new stored hash; `render_drums` walks on Mixolydian with its usable roots (D, E, G, A, B, C); `render_handdrum` renders 3 drums; `test_controls` has 3 drums in the sound menu. `render_chromatic` and `render_chip` leave the command list in `CLAUDE.md` and `docs/development.md`. All other host checks pass as on `main`. |
| F12 | Docs: PRD 0003 (Scales table and the decision "no major scale"), PRD 0021 (the table of walk roots), `README.md`, `docs/manual.md` (the scale table, the default scale in its pad drawing, sound 8, the tilt, no coin, no jump, no sparkle, no lo-fi), `docs/development.md`, `spec/handpan/docs/architecture.md`, `CLAUDE.md` (the index and the commands). PRD 0023 and PRD 0026 get the status "removed by PRD 0028 (date)". |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | the checks of F11 | they fail on `main` (scale 8 is chromatic, 2 hand drums) |
| M2 | F1–F9, F11, F12 | all host checks pass; F8 byte for byte; `orba` and `play` build; the flash freed |
| M3 | Frederik listens to scale 8 in `build/host/handpan/` and a cajón groove in `build/host/handdrum/` | by ear |
| M4 | Frederik plays `play` on the Orba: scale 8, the rain stick on scale 8, the cajón with the band, the busy case; then `orba` in daily use | F10 in the log; how it feels |

## Decision records

Taken with Frederik:

- **Leads and 8-bit live in the looper, the handpan firmware gets simpler.** Chromatic mode and 8-bit mode go from
  `orba`.
- **The cajón hand drum comes back on pad 8**, with the same band and bass as the djembe and the conga.
- **Scale 8 is Mixolydian** (Frederik: "love the idea"): the missing major mood. Not taken: Phrygian (one
  tonefield from Kurd and from Hijaz), Major (Ionian, brighter).
- **The scales go from bright to dark** (Frederik, strict order). Not taken: Akebono kept on pad 5 (Equinox and
  Akebono swapped), which would split the two Japanese pentatonic scales.
- **The colors move with their scales** (Frederik): Kurd stays orange, Hijaz red; Mixolydian takes yellow. Pad 5
  in setup still shows a known color for a known scale. Not taken: the colors stay on their pads.

Proposed by Claude, for Frederik's review:

- **LTO (ADR 0010) stays.** It came with chromatic mode, but removing it would make `orba` bigger and set it apart
  from the looper.
- **No migration of saved settings.** A saved sound 8 opens as the cajón. A saved scale opens the scale that now has
  its number, once, on Frederik's Orba; he picks his scale again. A migration needs a version in the saved settings
  for one power-on.
- **Kurd stays the first scale of a new Orba** (F14): the classic handpan scale, and the manual shows its notes.

## Open questions

None.

## Progress

| M | Result |
| --- | --- |
| M1 | The new checks against the firmware of `main`: `render_handpan` fails on 7 scales (the new order, Mixolydian), `test_controls` on the default scale (Kurd, F14), `render_handdrum` does not build (3 drums, `HAND_DRUMS` is 2) |
| M2 | 8-bit: the reverse of commit `781f3fa` (the only 8-bit commit in `firmware/handpan` and `tools/`) applied cleanly; the cajón is back in `hand_defs`. Chromatic: `chromatic.c`, `handpan_flat`, `handpan_key` (now `handpan_midi(0)`), the tilt octave, its flash and its log, `rain.off` and `rain.g` went. Scales bright to dark, Mixolydian, the colors with their scales, `controls_init` and `handpan_init` on Kurd. All 13 host checks pass; `make -C firmware/handpan` passes. F8: all 114 WAVs that `main` and the branch both render are byte for byte the same (the scale WAVs compared by name); the README sample too; the cajón WAVs byte for byte as at `781f3fa^`. The `render_handpan` hash is now 30f605b0 (the scale table only). Flash: `orba` 51,356 bytes (`main` 55,012: **3,656 bytes freed**), `play` 51,352 (`main` 55,540). Not on the Orba yet: F10, the feel |
| M3, M4 | Frederik flashed `orba` and checked it by hand in place of test 1 with `play` (the code adds no work to the audio interrupt, the cajón is the voice of PRD 0018: busy case 36.1 %): "all works". M3 (the WAVs) not done on its own; F10 not measured. Saved settings not migrated: the saved scale opened once as the scale with its old number |

## Test session

| # | Image | For | Do | Check |
| --- | --- | --- | --- | --- |
| 1 | `play` | M4: F1, F3, F5, F6, F10, F13–F15 | On the Mac: Vol+ at power-on (DFU), `dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin`. Hold "A" until the white flash, tap pad 5: yellow, teal, green, orange, blue, pink, violet, red; tap pads 1 to 8 and play a little on each (bright to dark?). Pick pad 1 (Mixolydian), play 1 minute, strike near the centre and at the edge (the same note), tilt toward you and away (no octave change, no flash). Turn the Orba over: the rain stick. Hold "A", tap pad 4: pads 6–8 wood brown; tap pad 8 (a soft cajón tone), drum 1 minute: bass, tone, slap, muted. Turn on drums and bass (patterns 4, then 8): the bass walks with high notes. Knock on the side (the shell, no Ding) and from below (the tak). Then the busy case for 1 minute: the cajón, drums 8, bass 8, a drone, the room at 100 %, fast drumming. **End on the Mac:** Vol+ and Vol− held 2 s, `python3 tools/read_status.py`, **then** `dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin` (your scale opens as the scale with its old number once: pick it again) | `isr_max_cycles` under 115,200 (40 %); `audio_err` 0; `debug[43]` rains counted; Frederik: Mixolydian by ear, the order, the colors, the cajón with the band |

