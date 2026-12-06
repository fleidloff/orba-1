# PRD 0008: Drones

- Status: done, checked by Frederik on the Orba
- Owner: Frederik
- Before: [PRD 0009](0009-pad-layout-without-play.md) (pad layout). It moves this menu from pad 6 to pad 3, and
  replaces user story 7: the Orba starts quiet, "A" + pad 3 fades the last pick in. The panic stop is gone.
- Changes: the ambience menu of [PRD 0003](0003-handpan-with-9-notes.md#ambience-8-natural-sounds) (pad 6: 8 natural
  sounds) and its entry toggle in [PRD 0006](0006-menu-entry-toggles.md)
- Touches: `firmware/handpan/ambience.c`, `firmware/handpan/ambience.h`, `firmware/handpan/controls.c`, `firmware/handpan/controls.h` (saved layout),
  `firmware/handpan/play.c` (lights, root, the level), `tools/render_ambience.c`, `tools/test_controls.c`,
  [PRD 0003](0003-handpan-with-9-notes.md) (ambience, lights, saved settings)

## Problem

The handpan has no sustained tone under it. A meditative session usually has a drone: a low root and fifth that
stays while you play. Today the Orba has only the band (it plays in bars) and the ambience (natural noise, no pitch).

The ambience menu (pad 6) uses all 8 pads for natural sounds. There is no free pad for a drone.

## Goal

1. 4 drones under the handpan, always tuned to the current root.
2. The drones are in the pad 6 menu: pads 1–4. 4 natural sounds stay, on pads 5–8.
3. The drone follows how loud you play: louder and brighter when you play hard, quieter and darker when you play
   soft.

## Users

| User | Wants |
| --- | --- |
| Frederik | a drone for a meditative session, in tune without a thought, picked like an ambience |

## User stories

1. I hold "A" and tap pad 6. The menu opens: pads 1–4 dim violet, pads 5–8 dim green. I tap pad 1. The tanpura fades
   in, on the root D and its fifth A.
2. The tanpura plays. I tap pad 7 (still in the menu). The tanpura fades out while the fireside fades in. Pad 7 is
   bright green.
3. The shruti box plays. I play softly for a while: the drone gets quieter and darker. I play hard: it comes back up
   and gets brighter. Not with each note, but over a few seconds.
4. A drone plays on D. I hold "A" and tap pad 4: the root goes to E♭. The drone moves to E♭ without a click.
5. A drone plays. I change the scale (pad 3 menu): the drone stays as it is. Every scale has the fifth.
6. Night plays. I hold "A" and tap pad 6: the night fades out. I tap "A" again and pad 6: the night fades in again.
7. I turn the Orba off and on. My drone fades in again.
8. Before the update, rain played. After the update, water drops play (rain is gone).

## Scope

### In scope

- 4 synthesized drones on pads 1–4 of the pad 6 menu.
- 4 natural sounds stay and move to pads 5–8: water drops, waterfall, fireside, night.
- Rain, ocean, wind and forest go.
- The drone level and brightness follow how loud you play.
- One sound plays at a time: a drone or an ambience.
- New menu lights: drones violet, ambiences green.
- The pick is saved over a power cycle; old saves map to the new pads.

### Out of scope

- A drone and an ambience together (Frederik: simpler, and less load).
- A scale note in the drone (a third, a second). All 4 drones hold root and fifth (Frederik).
- A drone level dial. The level is fixed, like the ambience; it can come later.
- A drone in the room (reverb and echo). The drone stays dry, like the bass and the ambience: the low notes would get
  muddy, and a drone is already a long sound.
- A drone that follows the band clock. The drone has its own slow time.
- A drone that follows the handpan sound of [PRD 0007](0007-handpan-sounds.md).

## Drones

All 4 hold the root and the fifth, in the same fixed range as the bass (D2 for the root D; a root shift folds it back
into that range, PRD 0003). The small speaker plays little at D2, so the overtones carry the pitch. The sounds are
proposals from memory; M1 renders them, and Frederik sets them by ear.

| Pad | Drone | How (proposal) | Character |
| --- | --- | --- | --- |
| 1 | Tanpura | 4 plucked strings in a slow cycle (fifth, root, root, low root), every 4–5 s; long buzzing tails with many overtones (Karplus-Strong or the resonators of `modal.c`) | the classic Indian drone, it moves all the time |
| 2 | Shruti box | reed tones (pulse waves) on root, fifth and octave through a soft filter; the bellows swell every 6–8 s | warm, breathing |
| 3 | Soft pad | sines on root, fifth and octave, each a little detuned, so they beat slowly | smooth, very calm |
| 4 | Overtone drone | a low root (saw wave) through a slowly moving narrow band filter, so single overtones sing out; the fifth very quiet | like throat singing, a little mystic |

The ambience pads after the change:

| Pad | Sound | Was |
| --- | --- | --- |
| 1–4 | the 4 drones above | rain, water drops, waterfall, ocean |
| 5 | water drops | wind |
| 6 | waterfall | fireside |
| 7 | fireside | night |
| 8 | night | forest |

## How it works

- **The menu** stays as today (PRD 0003, PRD 0006). "A" + a tap on pad 6 opens it and toggles the last pick: on
  fades out, off fades in the last drone or ambience. In the open menu a tap on pad k fades k in; a tap on the lit pad
  fades it out; a tap on another pad crossfades (3 s). A drone and an ambience crossfade like two ambiences. A tap on
  "A" or 4 s without a touch closes the menu. The panic stop leaves the sound playing.
- **One at a time.** The crossfade can run two for 3 s, as today. The load stays at most as high as two ambiences.
- **Tuned to the root.** A new root moves the drone to the new pitch with a crossfade of about 1 s, after the root
  rests for 0.5 s. So a dial turn over many steps does not sound like a siren. The scale changes nothing.
- **How loud you play.** The drone uses the played strengths as the band does (PRD 0003: soft 0.15 and below, hard
  0.75 and above), but its own average moves only 10 % a note (the band: 20 %), so one soft note moves it less than
  1 dB. Soft playing: −8 dB and darker (a lower filter cutoff, fewer overtones). Hard playing: full level and bright.
  It glides with a time constant of 1.5 s, as the band, also when the band is stopped. When you stop playing, the
  drone keeps its level and brightness. The first start: full level, as the band.
- **Level:** fixed, under the handpan, near the bass at soft playing. Set by ear in M1 and M4.
- **Lights:** the pad 6 menu shows pads 1–4 dim violet and pads 5–8 dim green, the sound that plays bright in its
  color. Off: all dim.
- **Saved.** `ambience_pick` 0..7 is now the pad (pad 1..8). The saved layout version goes up by one, so an old save
  can be told apart. An old save maps to the new pads: water drops 2 → 5, waterfall 3 → 6, fireside 6 → 7, night 7 →
  8; the removed sounds to the nearest kept one: rain → water drops (5), ocean → waterfall (6), wind → night (8),
  forest → night (8). On and off stay as they were.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The pad 6 menu: pads 1–4 the 4 drones of [Drones](#drones), pads 5–8 water drops, waterfall, fireside, night. Rain, ocean, wind and forest are removed. |
| F2 | One sound plays at a time. A tap on another pad crossfades in 3 s, drone or ambience. Opening the menu toggles the last pick (PRD 0006). |
| F3 | Each drone holds the root and the fifth in the range of the bass. Its fundamental is within 1 cent of the root. A root change moves it after 0.5 s of rest, with a crossfade of about 1 s and no click. A scale change does not change it. |
| F4 | The drone follows a rolling average of how loud you play (10 % a note): soft −8 dB and darker, hard full level and brighter; it glides with a time constant of 1.5 s; also when the band is stopped; it keeps its state when you stop playing. One soft note moves it by less than 1 dB. |
| F5 | The drone is dry (not in the room). The panic stop leaves it playing. |
| F6 | Menu lights: pads 1–4 violet, pads 5–8 green; dim, the one that plays bright; off: all dim. |
| F7 | The pick is saved over a power cycle. An old save maps to the new pads as in [How it works](#how-it-works). |
| F8 | The audio load with the busy case (drums 8, bass 8, a drone crossfading to an ambience, room 100 %, chords) stays within 40 % ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). The firmware still fits the 48 KB of code flash. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F3, F4: `tools/render_ambience` renders the 4 drones (on D, on another root, soft against hard playing) and the 4 kept ambiences in `build/host/ambience/` | Frederik listens and sets the drones by ear; the 4 kept ambiences render as today; the checks: the pitch (1 cent), the level and brightness follow, no click at a root change or a crossfade **Done.** Frederik, after the WAVs: "very nice"; the 4 drones stay as rendered. See [Built](#built) |
| M2 | F2, F6, F7 as checks in `tools/test_controls.c` (the user stories above) | they fail on `main` **Done:** 10 new checks; on `main` they do not build (no `controls_menu_light`) and old saves are not mapped |
| M3 | F1–F8 in the firmware; PRD 0003 and the code comments updated | the project's checks pass; the firmware size **Done:** the 9 host checks pass, the firmware builds without warnings; `orba.bin` 42,176 of 49,152 bytes (+1,472) |
| M4 | Frederik plays the user stories on the Orba, then the busy case of F8 | by hand; `isr_max_cycles` at most 115,200 (40 %), `debug[20]` and `debug[25]` the ambience part. Test with `play.bin`, then flash `build/fw/orba.bin` back (the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) **Done:** the user stories by ear in test 1 ("really nice", all as expected); the busy case at 36.7 % in test 4; the sound loops made cheaper after test 2. See [Test session](#test-session) |

## Built

- `firmware/handpan/ambience.c`: the 4 drones beside the 4 kept natural sounds, one slot each for a crossfade.
  - **Tanpura:** 4 strings (fifth A2, root D3 twice, the second 0.12 Hz sharp so it beats, the low root D2), plucked
    in a cycle of 4–5 s with a longer rest after the low root. Each string is a saw (PolyBLEP, no aliasing) through
    a resonant low-pass whose cutoff falls from the 25th harmonic in about 1.2 s (the buzz of the bridge), with a
    4 ms attack and a 3.5 s decay (the low root 5 s).
  - **Shruti box:** 3 reeds (pulse waves of 26–36 % on root, fifth and octave) through a soft low-pass. The bellows
    swell every 6–8 s with a dip as they turn; more air is louder and brighter.
  - **Soft pad:** sines on the root, the fifth and the octave, each with a quieter twin 0.17–0.29 Hz off, so it beats
    every 3–6 s; playing hard adds the twelfth and the double octave. Changed by
    [PRD 0019](0019-soft-pad-loud-enough.md): the octave, the twelfth and the double octave stronger, and the level
    set by ear (A-weighted), not by rms.
  - **Overtone drone:** a low saw (its dark body) and a narrow band-pass that glides in 0.35 s from one harmonic to
    another every 2.5–5 s (harmonics 5–7 soft, up to 13 hard); the fifth a quiet sine.
  - The drone level and brightness follow the played strengths (`ambience_follow`); the root follows
    `ambience_root` after 0.5 s of rest, with a 1 s crossfade. Everything slow runs every 32 samples, counted from the
    start, so the block size still does not change the sound.
- `firmware/handpan/controls.c`: saved layout version 2; a version 1 save maps its ambience to the new pads.
  `controls_menu_light` gives the drum, bass and ambience menu lights (moved from `play.c`, so the host can check
  them). `firmware/handpan/play.c`: the root and each played strength go to the drones.
- `tools/render_ambience.c`, all checks pass:
  - the drones at rms 0.020–0.022 (the bass: 0.022–0.036), the natural sounds as before (0.001–0.009);
  - root and fifth on D and on C#: 0.0 cents off (the measure has 0.2 cent steps);
  - soft against hard: −7.6, −8.0, −8.6, −9.1 dB, brightness 0.48–0.84 of hard;
  - the soft pad: −0.87 dB in the first 0.3 s after soft playing starts, at the soft level within 0.1 dB after 5 s,
    kept after the playing stops; one soft note (0.15) after hard playing: −0.89 dB;
  - a dial from D to C, a step every 0.2 s: no change until the root rests 0.5 s, then C3 within 0.0 cents; no step
    in a root crossfade larger than in the drone before or after it; a drone to fireside crossfade without a gap or
    a click;
  - on the Mac 11.5–12.6 ns a sample, as rain (12.6 ns), the costliest of the old sounds.
- To listen to (25 s each): `build/host/ambience/1_tanpura.wav` … `4_overtone.wav` on D, `_csharp` on C#, `_soft`
  after soft playing, `_root` with the dial from D to C at 8 s; `5_drips.wav` … `8_night.wav`.

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` (M4, the drones) | M4, F1–F8 | First listen to the WAVs on the Mac (see [Built](#built)). Then on USB, speaker. Hold "A", tap pad 6: the menu, pads 1–4 dim violet, 5–8 dim green. Tap pad 1 (the tanpura fades in on D2 and A2), then each drone and pad 7 (the fireside crosses over, pad 7 bright green). Play softly for 20 s (the drone gets quieter and darker over a few seconds), then hard. With a drone on: "A" + pad 4 (root to E♭: the drone moves after 0.5 s, no click), then dial the root over many steps (no siren); "A" + pad 3, another scale (the drone stays). Double tap pad 5 (panic): the drone plays on. Turn off and on: the drone fades in again. Then the busy case for a minute: drums 8, bass 8, start the band, room at 100 %, a drone crossfading to an ambience, many notes and chords. End with both volume buttons | Frederik: which drones stay, their order and level under the handpan; `isr_max_cycles` at most 115,200 (40 %); `debug[20]` and `debug[25]` the ambience part (PRD 0003 test 18: 9.9 % with two natural sounds); `debug[31]` 1 (the saved settings of version 1 loaded and mapped); no errors. Then flash `build/fw/orba.bin` back **Done, by ear.** Frederik: "really nice", every story worked as expected. The status block was lost: it was read after a later short start (15.7 s, 2 touches, no band). That short run: no errors, the version 1 save loaded and mapped; `isr_max_cycles` 68,865 (23.9 %); the ambience part alone up to 38,571 cycles (13.4 %), with one sound playing (the natural sounds of PRD 0003: 9.9 % at most for two in a crossfade). So the busy case could pass 40 % (about 30.7 − 5.4 + 2 × 13.4 = 52 %). Added: `debug[33..40]`, the slowest ambience part while only sound 1..8 plays, and `debug[41]` in a crossfade |
| 2 | `play` (M4, load per sound) | F8 | On USB, speaker, no band. Hold "A", tap pad 6, then tap pads 1 to 8 one after the other, about 10 s each (the 3 s crossfade, then 7 s alone). Then the busy case for a minute: drums 8, bass 8, start the band, room at 100 %, a drone crossfading to another drone and to a natural sound, many notes and chords. End with both volume buttons, then read the status at once | `debug[33..40]` the cost of each sound alone, `debug[41]` a crossfade; `isr_max_cycles` at most 115,200 (40 %); `debug[19..28]` the parts. If a drone costs much more than a natural sound, it gets cheaper next **Done** (93 s, 27 touches, the band did not run): no errors; touch-to-sound 4.3 ms average, 4.7 ms at most; `isr_max_cycles` 87,219 (30.3 %). Each sound alone, the slowest ambience part: tanpura 9.9 %, shruti box 11.0 %, soft pad 16.2 %, overtone 10.2 %, water drops 4.6 %, waterfall 3.5 %, fireside 5.8 %, night 9.9 %; a crossfade 20.5 %. Not the tanpura: the soft pad (8 sines) was the worst. Cause, from the ARM code: every float compare (`x < 0 ? -x : x`, the phase wrap `p >= 1`, the PolyBLEP edges, the fade clamp) copies the FPU flags to the core (`vmrs`) and branches; the soft pad had 3 of them per sine and sample, the fade 4 per sound and sample. Changed, the sound the same (all render checks pass, the same levels and pitch): 32-bit integer phases that wrap by themselves, integer compares for the PolyBLEP edges, `fabsf` as `vabs`, the fade with `vmaxnm` and `vminnm`, the night's steps computed once at its start. No sound loop has a `vmrs` now |
| 3 | `play` (M4, lighter sounds) | F8 | As test 2: pad 6 menu, pads 1 to 8 about 10 s each, no band. Then the busy case for a minute: drums 8, bass 8, start the band, room at 100 %, a drone crossfading to another drone and to a natural sound, many notes and chords. End with both volume buttons and read the status at once, before a new start | `debug[33..40]` well below test 2 (the soft pad below 16.2 %), `debug[41]` below 20.5 %; the busy case: `isr_max_cycles` at most 115,200 (40 %), `debug[19]` above 5 % (the band ran); Frederik: the sounds as before. Then flash `build/fw/orba.bin` back **Done** (88 s, 26 touches; the band did not run again: drums and bass 0.2 %): no errors; touch-to-sound 4.2 ms average, 4.7 ms at most; `isr_max_cycles` 76,679 (26.6 %, test 2: 30.3 %). Each sound alone: tanpura 8.5 % (was 9.9), shruti box 7.8 % (11.0), soft pad 10.2 % (16.2), overtone 6.0 % (10.2), water drops 3.2 % (4.6), waterfall 2.8 % (3.5), fireside 5.1 % (5.8), night 7.6 % (9.9); a crossfade 14.5 % (20.5). Still above the 9.9 % of two old sounds in a crossfade. The busy case is still not measured (Frederik skipped it). Frederik keeps the tanpura |
| 4 | `play` (M4, the busy case) | F8 | Only the busy case, for a minute or two. Hold "A": tap pad 1, then pad 8 of the drum menu (drums 8); tap "A", hold "A", tap pad 2, then pad 8 (bass 8); hold "A", tap pad 5 (the band starts). Room at 100 % (hold "A" on pad 8 and turn clockwise). Hold "A", tap pad 6, pick the soft pad (pad 3); after 5 s pad 2 (shruti box), after 5 s pad 7 (fireside), then back to pad 3. Play many notes and chords all the time, also during the crossfades. End with both volume buttons and read the status at once | `debug[19]` above 5 % (the band ran); `isr_max_cycles` at most 115,200 (40 %); `debug[19..23]` the parts of the slowest block. Then flash `build/fw/orba.bin` back **Done** (82 s, 92 touches, 28 dial steps): no errors; touch-to-sound 3.8 ms average, 5.5 ms at most. `isr_max_cycles` 105,791 (36.7 %): F8 passes. The slowest block: drums and bass 11.9 %, ambience 15.4 %, handpan 0.2 % (no strike in that block), room 8.3 %, limiter 0.8 %. Each part on its own at most: 13.5 %, 17.0 %, 12.0 %, 8.7 %, 0.9 %. A crossfade 17.0 % (soft pad 11.6 %, shruti box 9.0 %, night 7.6 % alone): more than the 9.9 % of two old sounds, so "at most as high as two ambiences" is not met; the 40 % of F8 is |

## Decision records

Taken with Frederik:

- **The drones share the pad 6 menu with the ambience.** Pads 1–4 drones, pads 5–8 the 4 ambiences he keeps: water
  drops, waterfall, fireside, night (the old pads 2, 3, 6, 7). Rain, ocean, wind and forest go.
- **One sound at a time.** A drone or an ambience, never both: simpler, and less load. The menu works as before.
- **Two colors in the menu.** The drones and the ambiences look different.
- **Root and fifth for all 4 drones.** Every scale has the fifth, so every drone fits every scale. A scale note (a
  third) was considered and dropped.
- **The drone follows how loud you play, in level and brightness.** The same played strengths as the band, so the
  whole Orba breathes with the player. Its own average moves 10 % a note (the band: 20 %): with the band's average,
  one soft note after hard playing moved it about 1.6 dB, against F4 (Frederik, while building).
- **A drone crossfade may cost more than two old sounds** (17.0 % against 9.9 %; Frederik, after test 4). F8 passes
  at 36.7 %, and while two sounds crossfade the pads pick in the open menu, so no new note strikes then (only a tap
  on "A" closes the menu early, and notes struck before still ring).
- **Built before PRD 0009, on pad 6** (Frederik, while building). PRD 0009 moves the menu to pad 3 later.
- **The open questions 2–5, as proposed:** violet for the drones; a 1 s crossfade after 0.5 s of rest; the drone stays
  dry; this PRD takes the version step to 2, so PRD 0007 uses the `spare` byte at version 2.

## Open questions

1. The 4 drones and their order: set by ear in M1.
2.–5. Taken, see [Decision records](#decision-records).
