# PRD 0007: Handpan sounds

- Status: done, checked by Frederik on the Orba
- Changed by: [PRD 0018](0018-hand-drums.md): singing bowl, bell and marimba went; the 5 others are on pads 1–5 of
  the sound menu, the hand drums on pads 6–8
- Owner: Frederik
- Blocked by: [PRD 0009](0009-pad-layout-without-play.md) (pad layout, done). It freed pad 4, "the sound pad".
- Changes: the handpan voice and the setup table of [PRD 0003](0003-handpan-with-9-notes.md) (a menu on pad 4)
- Touches: `firmware/handpan/handpan.c`, `firmware/handpan/handpan.h`, `firmware/handpan/controls.c`, `firmware/handpan/controls.h`,
  `firmware/handpan/play.c` (lights, actions), `tools/render_handpan.c`, `tools/test_controls.c`,
  [PRD 0003](0003-handpan-with-9-notes.md) (setup table, lights, saved settings). The bass (F6) follows through the
  shared voice, so `firmware/handpan/bass.c` does not change.

## Problem

The 9 notes have one sound: the handpan. The scale and the root change the notes, but never the timbre. After a while
every session sounds the same.

Setup mode has no free pad for a new setting: pads 1 to 8 each have one. PRD 0009 frees pad 4
for the sound.

## Goal

1. 8 sounds for the 9 notes: handpan, singing bowl, bell, kalimba, marimba, steel pan, santur and acoustic guitar.
2. "A" + the sound pad opens the sound menu, like the other menus: pad k picks sound k, and you hear it at once.
3. Every pad has one meaning. The sound pad opens the sound menu and does nothing else. Pad 8 (the room) stays as
   it is.

## Users

| User | Wants |
| --- | --- |
| Frederik | another instrument for a session, picked like a scale, without a display and without a restart |

## User stories

1. I play the handpan. I hold "A" and tap the sound pad. All pads glow dim amber, pad 1 (handpan) bright. I tap
   pad 2: a soft Ding sounds as a singing bowl. I tap "A": the menu closes. All my notes now sound as a singing bowl.
2. The sound menu is open. I tap pad 5: a soft Ding sounds as a marimba. I wait 4 s: the menu closes.
3. After the update the Orba sounds as before: sound 1, the handpan.
4. The bass plays. I pick sound 5 (marimba). The bass now sounds wooden too.
5. I turn the Orba off and on. The singing bowl is back.

## Scope

### In scope

- 8 sounds for the handpan notes, each a table for the existing voice (3 partials, the mallet pulse).
- The sound menu on the sound pad, its lights and the preview Ding.
- The bass follows the sound (F6). The sound is saved over a power cycle.

### Out of scope

- Which pad is the sound pad, and moving other settings to free it: PRD 0009.
- The room on pad 8: its on/off, the mix and the sound stay as in PRD 0003.
- A second meaning on any pad: no dial on the sound pad, no sound setting on pad 8.
- A sound per pad or per scale. One sound for all 9 notes.
- A room mix per sound. One mix for all sounds: with a mix per sound, it is not clear what happens after you dial.
- A dial that morphs between sounds. Interpolated ratios between two inharmonic sounds give odd in-between timbres.
- More than 3 partials per voice. It would raise the audio load ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)).
- The bump (the shell knock). The thump stays the metallic shell for every sound; its ring strikes handpan voices,
  so it uses the new sound.
- Tremolo, vibrato or any other modulation. Since [PRD 0016](0016-livelier-handpan.md): a short pitch glide at a hard
  strike (only there).
- "A" held alone. It stays as today (the Ding, damped after 400 ms) and stays free for a later setting.

## Sounds

All 8 use the same voice: 3 decaying partials and a half-sine mallet pulse. A sound sets per partial the frequency
ratio, the decay share and the level in the middle and at the edge; and for the whole sound the decay time
(`a + b / f` ms, today `250 + 90000 / f`) and the mallet width (today `(2.4 - 1.8 s) (1 - 0.4 p)` ms). The ratios are
proposals from memory; M1 renders them, and Frederik sets them by ear.

| # | Sound | Ratios | Decay share | Level middle / edge | Decay ms | Mallet ms | Character |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | Handpan | 1 : 2 : 3 | 1, 0.55, 0.35 | 1, 0.3, 0.12 / 0.55, 1, 0.8 | 250 + 90000 / f | 2.4 − 1.8 s | today's sound, bit for bit |
| 2 | Singing bowl | 1 : 1.003 : 2.71 | 1, 1, 0.45 | 0.6, 0.4, 0.15 / 0.45, 0.3, 0.5 | 1200 + 150000 / f | 3.0 − 1.4 s | the two near partials beat slowly (0.4 Hz at the Ding) |
| 3 | Bell | 1 : 2.76 : 5.4 | 1, 0.45, 0.22 | 0.85, 0.4, 0.15 / 0.5, 0.75, 0.45 | 600 + 160000 / f | 1.6 − 1.0 s | a free metal bar (the glockenspiel series), bright, long |
| 4 | Kalimba | 1 : 6.27 : 17.55 | 1, 0.12, 0.05 | 1, 0.3, 0.1 / 0.8, 0.6, 0.3 | 150 + 45000 / f | 1.2 − 0.6 s | plucked; a clamped tine, the overtones a short plink |
| 5 | Marimba | 1 : 4 : 10 | 1, 0.25, 0.1 | 1, 0.22, 0.05 / 0.8, 0.5, 0.18 | 60 + 45000 / f | 2.4 − 1.4 s | wooden, dry |
| 6 | Steel pan | 1 : 2 : 4 | 1, 0.6, 0.3 | 0.8, 0.5, 0.25 / 0.5, 0.8, 0.5 | 100 + 40000 / f | 1.4 − 0.9 s | a rubber stick, octave and double octave, short, bright |
| 7 | Santur | 1 : 1.006 : 2 | 1, 1, 0.4 | 0.51, 0.42, 0.3 / 0.38, 0.34, 0.51 | 400 + 100000 / f | 0.8 − 0.4 s | a hammered pair of strings, a fast shimmer |
| 8 | Acoustic guitar | 1 : 2 : 3 | 1, 0.5, 0.3 | 0.58, 0.46, 0.32 / 0.36, 0.52, 0.46 | 200 + 150000 / f | 0.5 − 0.25 s | plucked near the bridge; with 3 partials a thin guitar |

The 8 sounds and their order, set by Frederik by ear in M1 (listening 1 to 3). Changed from the first proposal: the kalimba has the ratios of a clamped bar
(1 : 6.27 : 17.55, not 1 : 5.9 : 11). The decay shares must fall from the fundamental to the third partial (the
render ends the partials from the last). A wide mallet pulse has gaps in its spectrum (the first at 1.5 / width):
wider than about 3 ms, soft high notes go quiet.

Dropped after listening (their values are in the git history): tongue drum, felt handpan, vibraphone, crystal glass,
gamelan, harp (too close to each other or to the handpan); timpani, log drum, electric piano, agogo bell (listening
3).

A real acoustic guitar needs many harmonics and a body; 3 partials give a thin pluck. A string model (Karplus-Strong:
a delay line and a low-pass per voice, about 28 KB of RAM for 15 voices, less load than 3 partials) would sound like
a guitar, but it is a new voice, outside the scope of this PRD. Frederik keeps the 3-partial guitar (listening 3); a
string model is an idea for later.

M1 render (`tools/render_handpan`): the hard tap on pad 4 peaks at 0.11–0.15 for every sound (handpan 0.13); the
Ding rings to −60 dB in 2.4 s (steel pan) to 14.5 s (singing bowl); in every sound all 9 notes are within 10 dB of each
other. The audio load does not change: the same voice, only the table read at a strike.

## How it works

- **The menu** works like the scale menu: "A" + a tap on the sound pad opens it and changes nothing (a sound is never
  off, so there is nothing to toggle as in PRD 0006). A tap on pad k (with or without "A") picks sound k and strikes a
  soft Ding in the new sound, like the root step (strength 0.3). A tap on the lit pad plays the preview again. A tap
  on "A" or 4 s without a touch closes the menu.
- **One meaning per pad.** The sound pad has no dial. A turn on the ring in the open sound menu does nothing.
- **The change.** A note that rings keeps its sound. The new sound starts at the next strike of each note, so no
  click and no jump.
- **Saved.** The sound goes into the spare byte of `struct controls_saved` (now named `sound`). Old saves have 0
  there, which is the handpan, so the layout version stays 2 (set by PRD 0008).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | "A" + a tap on the sound pad opens the sound menu. Opening changes no setting. The sound pad has no other action: no dial, no toggle. |
| F2 | In the sound menu a tap on pad k (with or without "A") picks sound k and strikes a soft Ding (0.3) in the new sound. A tap on the lit pad strikes the Ding again. |
| F3 | A tap on "A" or 4 s without a touch closes the sound menu, as the other menus. The tap on "A" plays no Ding. |
| F4 | 8 sounds as in [Sounds](#sounds), each a table for the 3-partial voice. Sound 1 is today's handpan, bit for bit. The audio load stays as today. |
| F5 | A ringing note keeps its sound. A new strike uses the current sound. |
| F6 | The bass uses the current sound. |
| F7 | The sound is saved over a power cycle (the spare byte, layout version 2). A value out of range gives sound 1. |
| F8 | Menu lights: all 8 pads dim amber, the current sound bright. Setup mode overview: the sound pad dim amber. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F4: `tools/render_handpan` renders a phrase of every sound in `build/host/handpan/` | Frederik listens and sets the tables by ear; sound 1 renders bit for bit as today |
| M2 | F1–F3, F7 as checks in `tools/test_controls.c` (the user stories above) | the new checks fail on `main` |
| M3 | F1–F8 in the firmware; PRD 0003 and the code comments updated | the project's checks pass; the per-part load of `play` (`debug[19..28]`) as before |
| M4 | Frederik plays the user stories on the Orba | by hand. Flash `build/fw/orba.bin` (no `enter_dfu`; the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) |

## Decision records

Taken with Frederik:

- **The sound gets its own pad.** No pad has two meanings. This replaces the first decision of this PRD (pad 8
  opens the sound menu, the room mix stays on the pad 8 dial, the room on/off goes).
- **Pad 4.** PRD 0009 freed it for the sound.
- **Pad 8 stays as it is** (Frederik, during M3). The earlier idea to remove the room on/off (the mix alone, 0 % as
  off) is dropped: this PRD only adds the sound menu on pad 4.
- **Opening changes nothing.** A sound is never off, as a scale is never off.
- **A PRD, not an experiment PRD.** The sound is a table change of the existing voice, and the menu follows the
  scale menu. Nothing in it needs research first.

Other places that were considered:

| Option | Why not |
| --- | --- |
| Pad 8, shared with the room: the tap opens the sound menu, the dial sets the room mix (the second draft of this PRD) | two meanings on one pad |
| "A" held 3 s alone, opened on the release (the first draft of this PRD) | slower; needs a timer and progress lights; a palm mute in a pause can open it by mistake |
| A dial in the scale menu (pad 3 has no dial) | two settings that do not belong together in one menu |
| "A" + pad 3 again | in the scale menu that tap picks scale 3 |
| "A" held + a knock on the body (the bump is free in setup mode) | steps only, no direct pick; hard on a table; not tested in setup mode |
| "A" + Vol+ and Vol− together | two hands, easy to get wrong next to the vibration |
| A long press on a pad | a pad tap acts on its lift; a long press would change that rule |
| A pad held at power-on | a sound change needs a restart |

## Listening

| # | What | Files | Result |
| --- | --- | --- | --- |
| 1 | M1: the 8 sounds on the Mac, in headphones and on a small speaker | `build/host/handpan/sound_1_handpan.wav` to `sound_8_vibraphone.wav` (16 s each: the Ding and the 8 tonefields from low to high, a melody of soft and hard taps in the middle and at the edge, a chord, two bass notes as the band strikes them); `sounds_compare.wav` (the same motif in all 8, 2 s each) | Frederik: the felt handpan sounds very much like the tongue drum (both had a weak octave and fifth). Changed: the felt handpan keeps the handpan's octave and fifth, a little lower; the tongue drum is shorter. Frederik asked for 4 more candidates, among them a steel pan and a crystal glass |
| 2 | The new tongue drum and felt handpan, and the candidates 9 to 12 | `sound_2_tongue_drum.wav`, `sound_3_felt_handpan.wav`, `sound_9_steel_pan.wav` to `sound_12_harp.wav`; `sounds_compare.wav` (all 12, 2 s each) | Frederik: they all sound nice but too similar; handpan, bell, marimba, kalimba, singing bowl and steel pan stay. He asked for more instruments that sound more different, and for an acoustic guitar |
| 3 | The candidates for the last 2 places | `sound_7_timpani.wav` to `sound_12_guitar.wav`; `sounds_compare.wav` (all 12, 2 s each) | Frederik: the guitar and the santur also sound nice; they take the last 2 places. The order stays as rendered. M1 done |

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `play` | M4, F1–F8 | On USB, speaker. Play a few notes: the handpan as before (story 3). Hold "A" and tap pad 4: all pads dim amber, pad 1 bright. Tap each pad 1 to 8 in turn: each strikes a soft Ding in its sound (story 1). Tap the lit pad again: the Ding again. Close with a tap on "A" (no Ding), play every sound for a while. Open the menu, pick the marimba, wait 4 s: it closes (story 2). With the menu open, turn a finger on the ring: nothing changes. Hold a note ringing and pick another sound: the ringing note keeps its sound, the next strike has the new one (F5). Start the drums and the bass (pads 1, 2) and switch sounds: the bass follows (story 4). Knock on the side: the shell rings the Ding in the current sound. Then the busy case: drums 8, bass 8, room 100 %, a drone, many notes and chords, with the singing bowl (the longest ring) and the guitar. End with both volume buttons and read the status. Then turn off and on (without Vol+): the sound is back (story 5) | `isr_max_cycles` at most 115,200 (40 %); `debug[19..28]` the parts as before (PRD 0003 test 21: the handpan at most 7.7 %); `debug[19]` above 5 % (the band ran); no errors. Frederik: the sounds on the Orba speaker; the amber against the drum orange; the bass in each sound. Then flash `build/fw/orba.bin` back. **Result:** 214 s, 446 touches, all 9 pads, ended by the buttons; no fault, no restart, no audio, I2C or CapSense error. Touch-to-sound 4.0 ms average, 6.0 ms at most; longest loop pass 1.9 ms; no CapSense gap over 5 ms. `isr_max_cycles` 88,265 (30.6 %, under 115,200). The slowest block: drums and bass 13.6 %, ambience 2.2 %, handpan 5.6 %, room 8.3 %, limiter 0.9 %; each at most 13.6 %, 12.2 % (a drone crossfade), 11.5 %, 8.6 %, 0.9 %. The handpan peak is higher than in PRD 0003 test 21 (7.7 %): with the long sounds (singing bowl 14.5 s) more voices ring at once; the voice itself is unchanged, and all 9 notes ringing was possible before too. The band ran (`debug[19]`), the bass root moved 30 times; 6 bumps, 4 taks, 1 rain. 12 saves, none failed; settings loaded at power-on. Frederik: "very nice"; the sound is back after off and on; nothing to change. M4 done |

## Open questions

1. ~~The sound pad.~~ Pad 4 (PRD 0009 is done, Frederik).
2. ~~The 8 sounds and their order.~~ Set by ear in M1 (see [Sounds](#sounds)).
3. The menu color: amber (255, 190, 0), more yellow than the orange of the drum menu (255, 110, 0). Check on the
   Orba in M4.
4. F6: the bass follows the sound (PRD 0003: "one instrument"). Check on the Orba in M4.
