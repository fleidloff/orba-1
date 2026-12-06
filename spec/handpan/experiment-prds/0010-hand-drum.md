# Experiment PRD 0010: Hand drum on the whole surface

- Status: became [PRD 0018](../prds/0018-hand-drums.md), after tests 1 to 1j on `feat/exp-0010-hand-drum`
- Owner: Frederik
- Builds on: the touch features of [PRD 0003](../prds/0003-handpan-with-9-notes.md) (`touch.c`: strike, strength,
  damp, seams), the knocks of [PRD 0010](../prds/0010-tak-from-below.md) (`bump.c`), the sound menu on pad 4 of
  [PRD 0007](../prds/0007-handpan-sounds.md), the modal synth (`modal.c`), the vibration pulse of `play.c`
- Touches: `firmware/handpan/probe_drum.c` (new test image 26), `firmware/handpan/drums.c` and `drums.h` (6 djembe voices and
  `drums_hand`, only when built with `HAND_DRUM_PROBE`: `play` and `orba` stay byte for byte as on main),
  `tools/render_handdrum.c` (new), `tools/read_status.py` (log 26), `firmware/handpan/Makefile`. Only after the experiment:
  `play.c`, `controls.c`, ADR 0009 on main

## Problem

Today the Orba is a handpan: each pad is a note. Frederik wants to play it like a hand drum as well. The whole top
is one drumhead, and where and how you strike sets the stroke: a deep bass in the centre, an open tone, a sharp slap
at the edge. The concept is in [Appendix: the concept](#appendix-the-concept-frederik).

Nobody knows yet if it feels like a drum. The pads were made for notes, and the 48 KB flash of `orba` is almost full.
So we try it first in a test image, without a change to the daily firmware.

## Goal

1. Frederik plays a test image and knows if drumming on the Orba feels good, before we spend flash on it.
2. The test log shows if the sensors tell the strokes apart reliably.
3. If yes: a PRD adds 3 drums as 3 of the 8 sounds on pad 4 of `orba`. If no: this experiment is parked, like the
   marble maze.

## An addition, not a second firmware

- **It uses what `orba` has:** touch, strength, damp, knocks, the modal synth, the room, the band, the menus, power
  and the battery. A second firmware must copy all the daily-use code, the charger rule of
  [ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md) too. The marble maze (experiment PRD 0007)
  showed how much that is.
- **Switching:** a second firmware needs DFU and a computer. As sounds on pad 4, one tap changes from handpan to drum,
  and you drum along with the band.

## What the sensors give

Facts from [hardware.md, Pads](../../hardware/hardware.md) and PRD 0003:

- 25 sensors: 8 pads × 3, then "A" in the centre. Frames come at about 479 a second. A strike is reported with the
  second frame of a touch, and sound follows within 1–2 audio blocks (1.33 ms each).
- **The 3 sensors of a pad (measured in test 1c):** the inner sensor lies toward the centre, the two outer sensors
  at the rim, toward the neighbour pads. The share of the outer sensors rises from the centre to the rim: 0.16–0.40
  near the centre, 0.57–0.75 in the middle of a pad, 0.95–0.97 at the rim. (After test 1b, Claude read it the other
  way round, as a pad shaped like a slice; test 1c showed that was wrong.)
- The `position` of a strike (0 middle, 1 edge) is the edge toward the next pad, along the ring. It is not the
  distance from the centre.
- The inner sensors also see a touch on "A" (up to 0.6 of the centre signal). This may give a hint of the distance
  from the centre: a strike near "A" raises the centre signal a little. Not measured.
- `strength` comes from the first two frames: the contact area grows quickly with a hard strike. There is no
  pressure sensor.
- The IMU (accelerometer at 416 Hz, ±8 g) already tells a knock from below (tak) from a side knock (shell ring).

So two zones are certain: **"A" (centre)** and **the ring (pads)**. A third zone (the rim) is unknown. Test 1
measures it.

## Strokes, first guess

| Stroke | Gesture | Detection (first guess) | Sound |
| --- | --- | --- | --- |
| Bass | the hand over the centre | the strikes within 4 ms are one gesture: "A" touched, or the centre signal 50 or more in its frames (a palm over "A" without a firm touch). Since test 1h (zones by place, as on a drum). Before: "A" or 3 pads (1–1d), "A" with both sides of the ring (1e), both sides with "A" or 3 pads (1f, 1g): not reliable (Frederik) | round, long |
| Tone | fingers on the middle of a pad | one or two pads, without "A": the strongest pad has a rim value below 0.85 | open, clear pitch, medium decay |
| Slap | sharp fingertip strike at the rim | at most 2 pads, each with a rim value of 0.90 or more (0.85 in 1d–1g reached too far in, 0.93 in 1h was too far out). Its strength has its own scale: the signal 60 to 300 (a finger at the edge covers little: a slap read 118, a tone 195 in 1h; 60 to 200 in 1i made half the slaps full strength). Rim value: the two outer sensors over all three (the inner one minus the centre signal). Thresholds: 0.5 in test 1, 0.7 in test 1b (the slap took too much of the pad), the reverse rule in test 1c (swapped), 0.85 in test 1d | bright, short, noisy attack |
| Muted stroke | the other hand rests on a pad | a pad held 400 ms (the touch.c damp), not part of the gesture: each stroke is short and dry. A held "A" does not mute: it stays free for the menu (Frederik) | the same stroke, about a third of the decay |
| Shell knock | a knock on the body, no pad touched | the tak and shell ring of PRD 0010, as today | as today |

If the slap cannot be found reliably, the fallback is a slap on the seam between two pads (the seam rule of
`touch.c` already finds it), or strength alone (hard strikes on a pad slap).

## Sounds

- Built with `modal.c`: membrane modes (inharmonic, about 1 : 1.59 : 2.14 : 2.30 : 2.65 for an ideal membrane, fewer
  and shifted for a real drum), plus a short noise burst for the slap. Each stroke has its own mode table and
  decay.
- Three drums for the PRD later (Frederik), candidates: **djembe**, **conga**, **darbuka** (doum, tek,
  ka), **frame drum** (bodhrán). The test image starts with one: the djembe, because its three strokes (bass, tone, slap) match the
  zones best.
- The root (D2..D5, PRD 0014) could tune the drum. Not in the experiment.
- Haptics: a pulse per stroke, as each note today. Bass softer and longer, slap short and hard.

## Try first: the test image `probe_drum`

A test image like `m5` and `probe_pads`. It links only what it uses, so it is far under 48 KB (`m5`: 31 KB). Main,
`play`, `orba` and ADR 0009 do not change.

- **Surface:** `touch_frame` as today. Each gesture gets a stroke from the rules above.
- **Sound:** 6 djembe voices in the voice engine of the band (`drums.c`: modes, a mallet pulse, a noise burst):
  bass, tone, slap, each open and muted. Each stroke is a voice: a new strike on a ringing voice rings on from its
  state, as a membrane does. Volume 50, the limiter of `audio.c`.
- **Knocks:** a knock on the body plays the shell ring, from below the tak (`bump.c`, `handpan.c`).
- **Feedback:** a motor pulse on each stroke (bass 60 ms, tone 40 ms, slap 25 ms; up to 65 % duty, less when soft or
  muted). The LEDs show the stroke for 150 ms: bass blue on all LEDs, tone green on the pads struck, slap white,
  muted at half. A resting hand: its pad dim red.
- **Buttons:** Vol+ starts and stops the band (pattern 8 at 100 BPM), Vol− turns the vibration off and on.
- **Log** (`build/device/log_26.csv`), one row per touch, at the lift: the sensors of `play` (first, second, peak,
  inner, o_prev, o_next, center, contact_ms), latency_us (on the strongest pad of a gesture), pad (9 = "A"), flags
  (damped, seam), gesture (a counter, low 8 bits: rows with the same number were one gesture) and stroke (0 bass,
  1 tone, 2 slap, +3 muted, 255 none).
- **Status block:** debug[0] strokes, [1] touch-to-sound max (µs), [2] its average, [3] longest main-loop pass (µs),
  [4..9] bass, tone, slap, muted bass, muted tone, muted slap, [10] IMU, [11] side knocks, [12] taks, [13] most pads
  in one gesture.
- **End:** Vol+ and Vol− held 2 s, or after 10 minutes. The image goes to DFU (on battery it turns off: run it on
  USB), and `read_status.py` reads the status block and the log. Then flash `orba` back.
- **Image number:** 26; 25 is taken by `probe_speaker` on the parked branch.
- **Expression (since test 1):** a harder strike is louder and brighter: a narrower mallet, more and brighter
  strike noise, and for the slap a crack that grows with the square of the strength. Each strike varies a little
  (level ±0.5 dB, mallet width ±3 %), and the strike noise is the same each time (in test 1 it varied the level
  by ±3 dB at random).
- **A flat hand:** its pads land up to 20 ms apart, "A" up to 17 ms after the first pad. Pad strikes up to 30 ms
  after a stroke, next to its pads or with "A" in it, belong to it and play nothing; when they make it a bass, the
  tone or slap is choked (3 ms) and the bass plays. A bass within 30 ms of a tone or slap chokes it too (since test
  1d; debug[14] counts both).
- **Slap:** only when every pad of the gesture is at the rim (since test 1d).
- **Side knock:** the shell alone; the handpan's side knock also rings the Ding, its fifth and octave (since test 1d).
- **Level (since test 1b):** linear in the strength, not squared as the handpan: "A" reads much stronger than a pad
  (median strength 0.92 against 0.57), so the bass was 7.3 dB louder. The bass gain is 3.6 dB lower for the rest.
- **Size:** 37.3 KB of 48 KB.

## Experiment steps

| Step | What | Check |
| --- | --- | --- |
| E1 | the djembe voice on the host: `tools/render_handdrum.c` writes the strokes and a groove as WAVs | Frederik listens: does it sound like a hand drum? |
| E2 | `probe_drum` builds, the host checks pass | `make -C firmware/handpan`, all host checks of CLAUDE.md |
| E3 | test 1, zones: Frederik plays 10 strokes of each kind in a fixed order (centre, middle of each pad, rim of each pad, seams, muted) | the log: which stroke rule separates them, the error rate per stroke |
| E4 | the stroke rules from the E3 log, rebuilt | the E3 log replayed on the host gives the right strokes |
| E5 | test 2, feel: Frederik plays freely, with and without the groove, 5–10 minutes | how it felt (Frederik); latency and wrong strokes in the log |
| E6 | decision with Frederik | a PRD, or parked |

## Test session

| Step | Result |
| --- | --- |
| E1 | host checks pass. Peaks at strength 1: bass 0.29, tone 0.28, slap 0.29, muted 0.25–0.33 (a hard handpan note: about 0.2). Muted strokes 19 dB or more below the open ones after 100 ms. The groove with band pattern 4 peaks at 0.89. WAVs: `build/host/handdrum/strokes.wav` (bass, tone, slap at 0.3 / 0.65 / 1.0, then muted), `groove.wav`, `groove_with_band.wav`. Not heard yet |
| E2 | `probe_drum.bin` 36.9 KB; all host checks of CLAUDE.md pass; `orba.bin` and `play.bin` the same bytes as on main |
| E3 | test 1, headphones, 110 s, 317 strokes: bass 48, tone 59, slap 190, muted slap 20, muted bass and tone 0. Touch to sound 7.3 ms on average, 8.8 ms at most (4 ms of it the gather window); audio load 11.3 % at most; at most 3 pads in a gesture. The log was lost: `read_status.py` had 26 bytes for a 28-byte record (fixed), and `orba` was back on the Orba. Frederik: "felt like a drum"; tones often played as slaps (the muted tones too); most strokes sounded too similar, how you strike does not change the sound; the bass is too far below the tone (80 against 340 Hz) for an interesting rhythm: nearer, as on bongos, or none |
| E1b | host checks pass. Hard strikes peak at 0.30, soft (0.3) at 0.023–0.029, about 22 dB lower. A hard strike is brighter than a soft one: bass +22 %, tone +84 %, slap +23 % (first difference against the signal). Two equal strikes: within 0.3 dB. New WAVs in `build/host/handdrum/` |
| E3 | test 1b, headphones, 141 s, 384 strokes: bass 54, tone 128, slap 179, muted tone 9, muted slap 14; touch to sound 7.3 ms on average, 9.1 ms at most; audio load 17 % at most; log 518 rows. Frederik: slap and tone feel swapped, or the slap takes far too much of the pad; the tone much quieter than the bass on "A". The log: on each pad 3–4 strokes at a side share of 0.70–0.98, then 3–4 at 0.17–0.41. Claude read this as swapped (wrong: test 1c showed the slaps were at the rim, but 0.7 also caught the middle of the pad). "A" median strength 0.92, a pad 0.57: the bass 7.3 dB louder. A flat hand: 13 times two or three strokes (pads up to 20 ms apart). For test 1c: the rule reversed (a mistake), a flat hand one bass, the level linear |
| E3 | test 1c, 117 s, 280 strokes: bass 55, tone 198, slap 21, muted tone 6. Touch to sound 7.3 ms on average, 9.6 ms at most. A flat hand now plays one bass. Frederik: in test 1b the slaps were right, only far too big; now tone and slap are swapped; "much more natural to play". The log (pads 1, 3, 5, 7: 5 × middle, then 5 × rim): middle 0.57–0.75, rim 0.95–0.97, near the centre 0.16–0.40 (outer share). So the rule of 1b was right, with too low a threshold |
| E3 | test 1d, a jam of 71 s, 159 strokes: bass 32, tone 88, slap 39; 20 side knocks, 13 taks; touch to sound 7.3 ms on average, 8.8 ms at most. Frederik: the slap is in the right place, only at the rim ("great"); but a few fingers with one of them on the rim slapped; the tak from below is nice; a side knock rings the Ding as on the handpan, a drum should have the plain shell; a full hand sometimes played a high stroke. The log: in 6 full-hand landings the first 1–2 pads closed the 4 ms gesture before "A" came (5–17 ms later): a tone or slap, then the bass. Changes for test 1e: a slap only when every pad of the gesture is at the rim; late pads of the same hand (next to its pads, or with "A") join the landing for 30 ms and turn a tone or slap into a bass (the tone or slap is choked in 3 ms); a bass within 30 ms of a tone or slap chokes it; the side knock without the Ding. The 1d log replayed: 5 landings become a bass, two-hand flams (pads on opposite sides, 19–25 ms apart) stay two tones |
| E3 | test 1e, a jam of 38 s, 94 strokes: bass 39, tone 30, slap 25; 21 tones or slaps turned into a bass or choked. Frederik: "getting closer to something useful"; the full hand works better, but the bass triggers too often (3 pads already were a bass); side knocks "great now". His rule: the bass is "A" with pads on both sides (1–4 or 3–6 is one side; 1, 2, 5, 6 or 5, 4, 1 cover more than a half); "A" alone stays a bass. The 1e log by the new rule: of 57 bass gestures, 11 "A" alone and 12 "A" with both sides stay; 26 pads only and 8 "A" with one side become tones or slaps. The rule checked against all 512 pad sets |
| E3 | test 1f, a jam of 56 s, 135 strokes: bass 14, tone 67, slap 54. Frederik: "A" should not be needed for the bass: a whole hand that missed "A" played the high note; "still trying how to play this thing naturally". The 1f log by the rule without "A": 4 strokes become a bass (pads 1–5 twice, 1, 2, 3, 5, and 1 + 5 alone); Frederik: 2 pads without "A" are two hands, no bass (at least 3). Checked against all 512 pad sets |
| E3 | test 1g, a jam. The log was lost: `read_status.py` stopped with a dfu-util USB error ("Failed to retrieve language identifiers"), and the Orba then left DFU. Frederik: still not natural; the slap reaches too far into the pad, it must be at the very edge, and with at most 2 fingers; the bass and tone by finger patterns are not reliable. Claude proposed zones by place (bass = the hand over the centre, from "A" or the centre signal; the 1f log: under 4 or more pads mostly 80–190, under single strokes mostly 0–20), Frederik chose it. Also proposed for later: the contact area, the IMU. The log now has the centre signal and the contact area of each gesture |
| E3 | test 1h, a jam of 142 s, 596 strokes: bass 143 (77 from the centre signal without "A"), tone 332, slap 47, muted bass 13, muted tone 61; 4 side knocks, 20 taks. Touch to sound 7.3 ms on average, 8.9 ms at most; audio load 16.7 % at most. The log (1480 touches, 47 KB) failed to upload in one piece (LIBUSB_ERROR_IO); `read_status.py` now reads in 256-byte pieces with retries (about a minute). Centre signal: bass median 151 (50–204), tone 2 (0–49), slap 1: it separates. Contact area: bass median 2096, tone 1056, they overlap: no help. 42 basses came from one finger near the centre. Frederik: the bass "reliable now", "more natural overall"; the slap less accidental, but so far out that it cannot be hit hard. A slap read a median strength of 0.09. For test 1i: slap from 0.90, and its own strength scale (the 1h slaps: median 0.79) |
| E5 | test 1i, a jam of 141 s, 635 strokes: bass 139, tone 417, slap 66, muted 16; touch to sound 7.4 ms on average, 10.1 ms at most; audio load 18 % at most. `read_status.py` worked (42 s, 1919 touches) but printed nothing while it read: it now shows the progress. Frederik: "very nice overall. Like an instrument that is expressive and fun to play"; it needs practice, "you can play great rhythms with it"; the slap feels right, but always loud: half the slaps reached full strength (signal median 229). For test 1j: the slap scale 60 to 300 (the 1i slaps: median 0.70, 3 of 78 at full strength) |
| E5 | test 1j, a jam of 170 s, 631 strokes: bass 118, tone 365, slap 148; 10 side knocks, 9 taks; touch to sound 7.3 ms on average, 8.9 ms at most. Slap strength (scale 60 to 300): 10 % below 0.12, median 0.35, 1 of 164 at full strength. Frederik: "really nice. It's fun and I couldn't stop playing. I would keep it" |
| E6 | Frederik keeps it: the hand drum becomes a PRD (3 drums on pad 4, ADR 0009 first; see The way to a PRD) | Then, slowly, with a pause of 1 s between strokes: 10 × "A"; 10 × a flat hand on the centre; on pads 1, 3, 5 and 7: 5 × the middle of the pad, 5 × its outer rim with the fingertips; 5 × a seam; then the left hand resting on pad 8, 5 × a tone and 5 × a slap with the right. Then play freely for a minute, with and without the band (Vol+). End: Vol+ and Vol− held 2 s, then `python3 tools/read_status.py` |

## The way to a PRD

If E5 feels good, a PRD adds the drums to `orba`. It must settle:

- **Flash.** On main `play` uses 48,848 of 49,152 bytes (304 free), `orba` 48,800 (352 free). The drums
  need more. ADR 0009 (proposed, only on `feat/prd-0018-0019-damp-and-speaker`) builds the main-loop files with
  `-Os` and the audio files with `-O2`: on main that gives 3,380 bytes free in `play` (measured in a scratch build).
  A check that the audio code is the same machine code, and `debug[1]` and `debug[3]` in the first test.
- **The setup gesture.** Today a pad opens setup after "A" is damped (PRD 0013). In drum mode "A" is the bass. A palm
  resting on the centre, then a slap on a pad, is a normal drum stroke, and it would open setup. Decided
  (Frederik): "A" held stays the menu gesture and never mutes; only a hand resting on a pad mutes. Still
  open: a bass whose hand stays on "A" 400 ms, then a pad, opens setup.
- **Which sounds the drums replace.** Decided (Frederik, by ear on `orba`): 5 handpan sounds stay,
  1 handpan, 4 kalimba, 6 steel pan, 7 santur, 8 acoustic guitar; 3 drums take the places of 2 singing bowl, 3 bell
  and 5 marimba. Still open: the order of the 8 sounds on the pads, and which 3 drums.
- **The audio load:** 35.7 % of 40 % (ADR 0007). Drum strokes decay fast, so few voices ring at once. Measure the
  busy case with the band.

## Options considered

- **3 drums as sounds on pad 4 of `orba` (chosen, after the test):** one tap from handpan to drum, drums with the
  band, all daily-use code shared. Against: flash, and the setup gesture.
- **A second firmware (`firmware-2`, as the maze):** room for everything. Against: a copy of the daily-use code,
  DFU and a computer to switch, no drumming over the handpan's band.
- **Straight into `orba`, no test image:** saves one image. Against: ADR 0009 first, and flash spent before we know
  if it feels good.
- **WAVs only:** fast and cheap. Against: they show the sound, not the feel. Kept as E1.

## Risks

- **No third zone.** The sensors lie around the ring, not from the centre outward. If no rule finds the slap, the
  drum has two strokes plus the fallbacks.
- **Fast rolls.** A touch must lift before the same pad strikes again. Finger rolls on one pad may be missed. E3 and
  E5 show it.
- **Feel.** The pads are flat and hard. A drum lives on the bounce of the head. Only E5 answers this.
- **Flash for the PRD later**, see above.

## Out of scope

- The IMU to find the zone (centre vs edge). The accelerometer depends on how the Orba is held (hand, lap, table),
  and our code does not use the gyro. The capacitive sensors are the better source.
- Pitch bend by pressure (talking drum). There is no pressure sensor, only contact area. An idea for later: a held
  hand on one pad raises the pitch of the next stroke.
- Friction and rolling sounds (a finger dragged around the ring), tilt for the room size. Ideas for later.
- Changes to `play`, `orba`, `controls.c` or the saved settings.

## Open questions

1. Does a strike near "A" raise the centre signal enough to tell the inner part of a pad from its rim? (E3)
2. Which stroke rule for the slap: area, contact time, strength, seam? (E3, E4)
3. Is the latency good enough for a drum? The handpan feels fine; drums are less forgiving. (E5)
4. Does muting with a resting hand work, or does the resting hand make false strokes? (E3, E5)
5. For the PRD: which 3 drums, the order of the sounds on pad 4, and how does setup open in drum mode?

## Appendix: the concept (Frederik)

From Frederik's note "Orba Custom Firmware: Hand Percussion Concept", in short, with what this experiment does with
each part:

| Concept | Here |
| --- | --- |
| The 8 pads are one continuous drumhead | yes |
| Centre (≥ 4 pad tips): deep bass; mid ring (2–3 pads): open tone; rim (1–2 pads): slap | yes, with "A" as the centre; the rim is measured in E3 |
| IMU vectors tell centre from edge impacts | out: the capacitive sensors are the better source |
| Rim strike without pad contact: shell click | the tak and shell ring of PRD 0010, as today |
| Pressure raises the pitch up to +12 semitones | out, idea for later |
| Palm on the rim mutes the next strike | yes, with the damp of `touch.c` |
| A finger dragged around the ring: friction roll | out, idea for later |
| Haptics: soft for the centre, sharp for the slap | yes |
| Profiles: conga/bongo, darbuka, frame drum | candidates for the 3 drums, plus djembe |
| Tilt changes the room size | out, idea for later |
