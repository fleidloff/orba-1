# PRD 0018: Hand drums on pad 4

- Status: done, checked by Frederik on the Orba ("it sounds very good ... all good"), on
  `feat/prd-0018-hand-drums`
- Owner: Frederik
- From: [experiment PRD 0010](../experiment-prds/0010-hand-drum.md) (tests 1 to 1j on `feat/exp-0010-hand-drum`:
  "fun, I couldn't stop playing. I would keep it")
- Changes: [PRD 0007](0007-handpan-sounds.md) (3 sounds go, the 5 others move to pads 1–5, drums on pads 6–8),
  ADR 0009 (proposed, only on `feat/prd-0018-0019-damp-and-speaker`: `spec/handpan/adrs/0009-main-loop-code-for-size.md`;
  this PRD brings it to main and asks Frederik to accept it)
- Touches: `firmware/handpan/Makefile` (ADR 0009), `firmware/handpan/handdrum.c` and `handdrum.h` (new: the strokes from the
  touches), `firmware/handpan/drums.c` and `drums.h` (the drum voices, no more `HAND_DRUM_PROBE`), `firmware/handpan/handpan.c`
  (the side knock without the Ding in drum mode), `firmware/handpan/controls.c` and `controls.h` (the sound menu),
  `firmware/handpan/play.c` (routing, lights, vibration, log), `firmware/shared/audio.c` (the hand drums into the room),
  `firmware/handpan/room.c` and `room.h` (no echo, F17), `tools/render_room.c`, PRD 0003 (the room), `tools/test_handdrum.c` and `tools/handdrum_data.h` (new: the
  recorded touches of test 1j), `tools/render_handdrum.c`, `tools/test_controls.c`, `tools/read_status.py`,
  PRD 0007, [architecture.md](../docs/architecture.md), `CLAUDE.md`

## Problem

The Orba plays one instrument family: tuned, struck notes. Experiment PRD 0010 showed that the Orba can also be a
hand drum: the whole top is one drumhead, and where and how you strike sets the stroke. Frederik played the test
image `probe_drum` and wants to keep it. `probe_drum` is a test image: no menus, no saved settings, no daily use.

The daily image `orba` has 352 bytes of flash free (48 KB, measured). The drums do not fit without
ADR 0009, which frees about 3 KB (measured in a scratch build of main: 3,388 bytes free).

## Goal

1. 3 of the 8 sounds on pad 4 are hand drums, on pads 6, 7 and 8. You pick a drum as you pick a handpan sound.
2. With a drum picked, the whole top plays it as in test 1j: bass, tone and slap by place, muted by a resting hand.
3. The 5 handpan sounds that Frederik likes best stay, on pads 1 to 5: handpan, kalimba, steel pan, santur, acoustic
   guitar (today on pads 1, 4, 6, 7, 8).

## Users

| User | Wants |
| --- | --- |
| Frederik | to drum on the Orba, alone or with the band, and change to the handpan with one tap |

## User stories

1. I hold "A" and tap pad 4: the sound menu opens. Pads 1 to 5 glow amber, pads 6 to 8 wood brown. I tap pad 6: a
   soft tone of the first drum sounds. I tap "A": the menu closes.
2. I strike the centre with my flat hand: a round, low bass, all LEDs flash blue. I strike the middle of a pad with
   my fingers: the tone. I snap one or two fingertips on the outer edge: the slap.
3. My left hand rests on a pad. My right hand plays: every stroke is short and dry.
4. The band plays. I drum along; the band's bass plays in the handpan sound. A knock on the side sounds as the
   shell, without a Ding. A knock from below plays the tak.
5. The room is on. My drum strokes ring in the room, as the handpan does.
6. I strike softly: the stroke is soft and dark. I strike hard: it is loud and bright, and a hard slap cracks.
7. I turn the Orba off and on. The drum is still picked.
8. I hold "A" alone for 400 ms: the ready flash. I tap a pad: its menu opens, as with the handpan.

## Scope

### In scope

- ADR 0009 on main: the main-loop files with `-Os`, the audio files with `-O2`.
- The stroke rules of test 1j, in a portable module with a host test on recorded touches.
- 3 drums, each with bass, tone and slap, open and muted.
- The sound menu: pads 1 to 5 the handpan sounds, pads 6 to 8 the drums. Saved as `ctl.sound` today.
- In drum mode: the side knock without the Ding, the lights and the vibration per stroke, the room on the drums.

### Out of scope

- The handpan sounds 2 (singing bowl), 3 (bell) and 5 (marimba): their tables go.
- A dial or a menu per drum (tuning, decay). The root (D2..D5) does not tune the drums.
- Pitch by pressure, friction rolls, tilt for the room: ideas of the concept, for later (experiment PRD 0010).
- The third zone near the centre of a pad (measured in test 1c) as a fourth stroke.
- Other gestures for the menus. "A" held 400 ms, then a pad, stays as in PRD 0013 and 0017.

## How it works

From experiment PRD 0010; the numbers are the ones of test 1j.

- **A gesture:** the pad strikes within 4 ms. The strongest pad sets the strength.
- **Bass:** "A" is touched, or the centre signal reaches 50 in the frames of the gesture (a hand over the centre).
  "A" alone is a bass.
- **Slap:** at most 2 pads, each with a rim value of 0.90 or more. The rim value: the two outer sensors over the sum
  of all three (the inner sensor minus the centre signal). The slap's strength: the signal from 60 to 300.
- **Tone:** any other gesture.
- **A landing:** pad strikes up to 30 ms after a stroke, next to its pads or with "A" in it, are the same hand: they
  play nothing. When they make the landing a bass, the tone or slap is choked (3 ms) and the bass plays. A bass
  within 30 ms of a tone or slap chokes it too.
- **Muted:** a pad (not "A") held 400 ms that is not part of the gesture: each stroke is short and dry.
- **The sound:** the voice engine of the band (`drums.c`): modes, a mallet pulse, a noise burst, a crack. The level
  is linear in the strength. A hard strike is a narrower mallet, more and brighter strike noise, and for the slap a
  crack that grows with the square of the strength. Each strike varies a little (level ±0.5 dB, mallet ±3 %), with
  the same strike noise each time.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | ADR 0009 on main: `COLD` files with `-Os`, `HOT` files with `-O2`. The machine code of the `HOT` functions is the same as before (a disassembly diff), and `orba` and `play` build. |
| F2 | Pad 4's sound menu: pads 1 to 5 pick handpan, kalimba, steel pan, santur and acoustic guitar; pads 6 to 8 the 3 drums. The handpan sounds glow amber, the drums wood brown. The saved `ctl.sound` keeps its number, which now means the sound on that pad: no migration (Frederik picks again after the update). |
| F3 | With a drum picked, a pad or "A" strike plays a stroke by the rules of How it works, never a handpan note. |
| F4 | The stroke rules live in `handdrum.c` (portable C). `tools/test_handdrum.c` replays recorded touches of test 1j and gets the strokes that `probe_drum` played. |
| F5 | Bass, tone and slap per drum, open and muted. The muted voice is the open one with about a third of the decay (proposal: computed at the strike, not a second table, to save flash). |
| F6 | The level and timbre follow the strength as in test 1j. Hard strokes peak near 0.3, as a hard handpan note (0.2) and the band. |
| F7 | A late pad joins its landing and can turn it into a bass with a 3 ms choke, as in How it works. |
| F8 | In drum mode a side knock plays the shell alone; with a handpan sound it rings the Ding as today. The tak is the same for both. |
| F9 | Each stroke pulses the motor at the vibration level of PRD 0003 (off, low, medium, high): the bass soft and long, the slap short and hard. |
| F10 | Each stroke lights the pads: bass blue on all, tone green on its pads (since [experiment PRD 0012](../experiment-prds/0012-rainbow-notes.md) bass purple and tone amber), slap white, muted at half (as `probe_drum`). |
| F11 | A new drum in the sound menu strikes a soft tone, as a new handpan sound strikes a soft Ding. |
| F12 | The band, the ambience, the rain stick and the menus work as with a handpan sound. With a drum picked, the band's bass plays in the handpan sound (sound 1); low roots, high notes and a walk through the scale since [PRD 0021](0021-bass-with-a-hand-drum.md). Opening setup chokes a ringing drum as it chokes the Ding. "A" held 400 ms, then a pad, opens setup as today (PRD 0013, 0017). |
| F16 | The hand drums go through the room (pad 8), as the handpan: the reverb when the room is on. The band's drums stay dry. |
| F17 | The room's echo goes (PRD 0003): only the reverb stays, up to 1.3 times louder at full mix, so the room adds about as much as reverb and echo did (`render_room`: default +0.9 dB, full +3.3 dB over dry; main: +0.7, +3.3). |
| F13 | The audio load stays below 40 % (ADR 0007) in the busy case: band, ambience, a fast drum roll. Touch to sound below 12 ms (test 1j: 8.9 ms at most). |
| F14 | `orba` fits in 48 KB with at least 512 bytes free. |
| F15 | The play log records the gesture, the stroke, the centre signal and the contact area per touch, as `probe_drum`. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1: ADR 0009 on main, ADR accepted | `orba` and `play` build; free flash; the `HOT` disassembly is the same; Frederik flashes `orba`, plays 5 minutes (`debug[1]`, `debug[3]`) |
| M2 | F4: `handdrum.c` from `probe_drum.c`, the recorded touches as test data | `test_handdrum` passes; the replay gives the strokes of test 1j |
| M3 | F5, F6: the 3 drums. The djembe and 4 candidates (conga, darbuka, frame drum, cajón) rendered as WAVs; Frederik picks 2 by ear | `render_handdrum` checks pass; Frederik listens |
| M4 | F2, F3, F7–F12, F14–F17 in `orba` and `play` | all host checks; `orba` builds with F14 |
| M5 | Frederik plays `play`: the drums, the sound menu, the band, side knocks, the menus | F13 in the log; how it feels |

## Decision records

Taken with Frederik, in experiment PRD 0010:

- **An addition to `orba`, not a second firmware.** It shares all the daily-use code and changes with one tap.
- **5 handpan sounds stay (handpan, kalimba, steel pan, santur, guitar), 3 drums.** Frederik, by ear on `orba`.
- **The bass is the hand over the centre**, not a number of pads or both sides of the ring (tests 1b to 1g: not
  reliable). "A" alone is a bass.
- **The slap only at the very edge, with at most 2 fingers**, with its own strength scale.
- **A held "A" never mutes:** it stays the menu gesture. Only a hand on a pad mutes.
- **A drum's side knock is the plain shell**, no Ding.

Taken with Frederik, for this PRD:

- **The drum candidates:** conga, darbuka, frame drum and cajón besides the djembe; Frederik picks 2 by ear (M3).
- **The drums on pads 6 to 8**, together at the end; the handpan sounds move to pads 1 to 5. A saved sound keeps its
  number (no migration).
- **The band's bass plays the handpan sound** while a drum is picked: a tuned bass under the drums.
- **The drums go through the room**, as the handpan (not dry as in `probe_drum`).
- **The drum pads glow wood brown** in the sound menu, the handpan sounds amber.
- **"A" held 400 ms, then a pad, opens setup also in drum mode**: a bass is a short strike, and the ready flash
  warns.
- **The 4 ms gesture window stays**, as tested in 1d to 1j.
- **The room's echo on fast drum rhythms is no problem:** whoever finds it too much turns the room off on pad 8.
- **The echo goes:** `orba` had 304 bytes of flash free after M4, F14 asks for 512. Frederik: "we could
  live with reverb only and drop the delay". It frees 964 bytes of flash and 36 KB of RAM, and some audio load.

## Open questions

None.

## Progress

| M | Result |
| --- | --- |
| M1 | ADR 0009 in `firmware/handpan/Makefile` (`COLD` with `-Os`, `HOT` with `-O2`), the ADR rewritten for this PRD (still "proposed"). `orba` 45,764 bytes: 3,388 free (was 352). All 68 audio functions the same machine code as before (sizes and instructions, the addresses aside). Not yet on the Orba (`debug[1]`, `debug[3]`: with M5) |
| M2 | `firmware/handpan/handdrum.c` from `probe_drum.c` (which now uses it). `tools/test_handdrum.c`: 15 hand-made cases pass; the replay of 45 s of test 1j (`tools/handdrum_data.h`, 264 touches) gives every stroke that `probe_drum` played |
| M3 | 5 candidates in `drums.c` (`hand_defs`): djembe, conga, darbuka, frame drum, cajón; 3 voices instead of 6: a muted stroke is the same voice with 0.3 of the decays, at most 45 ms, the cajón's wires too. All checks of `render_handdrum` pass for each drum: hard strokes peak at 0.20 (bass) and 0.30 (tone, slap), muted 10 dB or more down after 100 ms, hard brighter than soft, equal strikes within 0.3 dB. WAVs: `build/host/handdrum/<drum>_strokes.wav` and `<drum>_groove.wav` (with band pattern 4). `probe_drum`: Vol− steps through the 5 drums. Next: Frederik picks 2 besides the djembe |
| M3 | Frederik picked by WAVs and on the Orba: djembe, conga, cajón (darbuka and frame drum went) |
| M4 | In `orba` and `play`: the sound menu (handpan, kalimba, steel pan, santur, guitar on pads 1–5, amber; the drums on 6–8, wood), `handdrum.c` gets the strikes that `controls.c` lets play, the drums into the room, the side knock without the Ding, lights, vibration, the log (32-byte records: gesture, stroke, area, centre), the band's bass in the handpan sound. `probe_drum` removed. Flash: `orba` first 1,092 bytes over; then one copy of the voice set-up, the drum tables compact (Hz, ms, level in hundredths), `NOT_PER_SAMPLE` (`-Os`) on functions of the audio files that run at start-up, on a new sound or in the main loop: `orba` 48,848 bytes, 304 free (`play` 256): **F14 (512 free) not met**. All host checks pass; `render_handpan` F8 now expects 1 sound without resonance (the kalimba; 3 such sounds went). Not on the Orba yet |
| M4 | F17, Frederik's proposal: the echo went. `orba` 47,884 bytes, 1,268 free (F14 met), `play` 1,220 free. The reverb up to 1.3 times louder at full mix (default +0.9 dB, full +3.3 dB over dry, as main with the echo). All 13 host checks pass |
| M5 | test 1, `play` on USB, 270 s, without the busy case: 996 touches; strokes per touch: bass 333, tone 257, slap 33, muted bass 20, muted tone 2; 9 side knocks, 15 taks. Audio load at most 29.1 %, no audio errors; touch to sound 6.1 ms on average, 10.1 ms at most; longest main-loop pass 1.8–1.9 ms, no CapSense gap over 5 ms (ADR 0009 does not slow the touches). Files: `build/device/prd0018_test1/` |
| M5 | test 2, the busy case (band, ambience, room, fast drumming), 51 s: audio load at most **36.1 %** (limit 40 %; PRD 0016 test 3 with the echo: 35.7 %); the slowest block: drums and bass 12.5 %, ambience 7.9 %, handpan and hand drum 7.5 %, room 7.3 %; each part at most: ambience 15.1 %, drums and bass 13.4 %, handpan and hand drum 11.2 %, room 7.4 %. Touch to sound: median 7.3 ms, 95 % under 8.6 ms, at most 10.2 ms. F13 met. Files: `build/device/prd0018_test2/` |
| M5 | Frederik: "it sounds very good. Menu works fine for me. Navigating while drum sound is active works as before. So, all good." The echo: "almost didn't miss" it; he liked it only on side knocks without playing, "but I can live without that". PRD done |

