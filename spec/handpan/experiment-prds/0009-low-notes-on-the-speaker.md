# Experiment PRD 0009: Low notes on the speaker

- Status: parked. Was PRD 0019. Built on the branch `feat/prd-0018-0019-damp-and-speaker`
  (commit 7736990, not pushed, not merged), together with [experiment PRD 0008](0008-natural-damp.md), and checked on the host. Dropped after M2 by ear: in
  `band_d2_on.wav` the low notes are "just ugly distorted", and Frederik judged the change more risk than help. M1
  (`probe_speaker`) and the test on the Orba were not done
- Owner: Frederik
- Touches: `firmware/handpan/speaker.c` and `firmware/handpan/speaker.h` (new), `firmware/shared/audio.c` (the speaker sound before the
  limiter, `audio_probe`), `firmware/handpan/probe_speaker.c` (new test image), `firmware/handpan/Makefile` (and ADR 0009, on the branch only),
  `firmware/handpan/play.c` (the test toggle), `tools/render_speaker.c` (new host
  check), CLAUDE.md (its command), `spec/hardware/hardware.md` (the measured speaker range)

## Problem

The Orba speaker is small (4 Ω, 3 W, hardware.md). It does not play low frequencies:

1. **The low notes lose their pitch.** PRD 0003 found that the speaker drops the D2 of the bass (73 Hz). The bass
   was moved to the edge, so its octave and fifth carry the pitch, but on the speaker it still sounds thin. Since
   PRD 0014, the Ding goes down to D2 too.
2. **A small change of the partials was not enough.** PRD 0003, M2: on the speaker, a bit more octave and fifth was
   not audible.
3. **The speaker gets energy that it cannot play.** The mix sends the full low end to the speaker. This energy is
   not heard, but it counts in the peak limiter (`audio.c`). When a low note and the band play together, the limiter
   turns the whole mix down for a sound that nobody hears.
4. **The low end of the drones and the kick is lost too** (PRD 0008: "The small speaker plays little at D2").

The firmware knows which output plays: PB4 is high with headphones and low without (`audio_headphones`,
hardware.md). Today it uses PB4 only for the volume table.

## Goal

1. On the speaker, you hear the pitch of the low notes: the Ding at D2 and D3, the bass, the drones.
2. On the speaker, the mix is not turned down for low sound that the speaker cannot play.
3. In headphones, nothing changes.

## Users

| User | Wants |
| --- | --- |
| Frederik | low notes that he can hear on the speaker (most use is without headphones), and the headphone sound as it is |

## User stories

1. I set the root to D2 and play the Ding on the speaker. I hear its pitch clearly, not only a soft knock.
2. I start the band with the bass on the speaker. I hear the bass line move with the root.
3. I play a drone on the speaker. It has a low body, not only its high overtones.
4. I plug in headphones while I play. The sound changes to the headphone sound without a click. I unplug them, and
   the speaker sound comes back without a click.
5. I play the busy case on the speaker. Nothing distorts, and the notes are not quieter than before.

## Scope

### In scope

- A speaker sound for the whole mix (handpan, bass, drums, drones, rain stick, room), only while PB4 is low.
- A measurement of where the speaker stops playing (M1).

### Out of scope

- Any change in headphones. The headphone output stays bit for bit as today.
- A setting or a menu for the speaker sound. It is always on when the speaker plays.
- A change of the notes, the octaves or the bass range (PRD 0003, PRD 0014).
- An equalizer for the high frequencies or a loudness change of the speaker volume table.
- Stereo (the speaker is mono).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | While PB4 is low (the speaker), the mix goes through the speaker sound before the peak limiter. While PB4 is high (headphones), the mix goes to the limiter as today, bit for bit. |
| F2 | The speaker sound splits the mix at fc: the low band (below fc) and the rest. fc is the lowest frequency that the speaker plays well, from the measurement of M1 (proposal: 150 Hz). |
| F3 | The low band makes harmonics: a nonlinear shape (proposal: full-wave rectifier, then a band-pass from fc to 4 fc) adds the 2nd, 3rd and 4th harmonics of each low note. The ear hears the pitch of the missing fundamental from them. Their level is set by ear (proposal: the harmonics peak at 0.5 times the peak of the low band). |
| F4 | The low band itself is turned down on the speaker (proposal: −12 dB below fc/2), so the limiter does not react to sound that the speaker cannot play. |
| F5 | A change of PB4 crosses over in 50 ms, without a click. The audio interrupt reads PB4 once each block. |
| F6 | No clipping, and the notes are not quieter: in the busy case on the speaker, the limiter turns the mix down less often than today (`tools/render_speaker.c`: the time with a gain under 1, against the mix without the speaker sound). |
| F7 | The audio interrupt stays at or under 40 % in the busy case: `isr_max_cycles` at most 115,200 ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). Today 35.7 %; proposal: the speaker sound costs at most 2 %. Per sample only multiplications, additions and `__builtin_fabsf`; no float compare (the M7 lesson). |
| F8 | `tools/render_speaker.c` checks F1–F6 and fails if one breaks: the headphone path is unchanged; a D2 note gets its 2nd, 3rd and 4th harmonics on the speaker path; the low band is at least 12 dB down; the crossover has no step larger than the largest step of the mix; the size of the render calls does not change the sound. It writes WAVs in `build/host/speaker/` (M2). |
| F9 | The test image `probe_speaker` plays a tone ladder on the speaker: a sine from 40 Hz to 640 Hz, one step each third of an octave, 2 s each, at a fixed level; LED n lights on step n. It ends with `enter_dfu`. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | `probe_speaker` (F9): where does the speaker stop? | Frederik says the first step he hears clearly (a phone recording helps). fc = that frequency; hardware.md gets the number. **Image ready:** `build/fw/probe_speaker.bin` (image 25), on the branch. Not run (dropped after M2) |
| M2 | On the Mac: `build/host/speaker/` with the busy case, the Ding at D2 and the bass, each as `off.wav` and `on.wav`, both through a model of the speaker (a high-pass at fc) | Frederik hears the pitch in `on.wav` and no distortion; he picks the level of F3. **WAVs ready** in `build/host/speaker/`: `busy`, `ding_d2` (hard, then soft), `band_d2` (drums 8, bass 8 at the root D2), `drone_d2` (the tanpura), each `_off.wav` and `_on.wav`. Through the model, the rms changes little (Ding +0.6 dB, band −1.2 dB, drone −0.8 dB): the harmonics replace low sound the model still passes. **Done.** Frederik: in `band_d2_on.wav` the low notes are \"just ugly distorted\". Dropped |
| M3 | F1–F8 in `speaker.c` and `audio.c`, the check in `tools/render_speaker.c` | the project's host checks pass; `make -C firmware/handpan` builds. **Done:** all host checks of CLAUDE.md pass, the firmware builds. Three changes against the proposals: (1) F3: a full-wave rectifier alone makes only the even harmonics (2f, 4f: the ear then hears the octave above). The odd ones come from a clip at 0.8 of the low band's envelope, `(|x + c| − |x − c|) / 2`, still only fabs, multiplications and additions. A steady D2: 2f −10.7 dB, 3f −14.6 dB, 4f −22.0 dB against the low band; the harmonics peak at 0.49 of it. (2) F4: the low band at −14 dB, not −12 dB: the crossover rises near fc, and with −12 dB the level at fc / 2 is only −10.6 dB. Measured −12.2 dB at 75 Hz, −13.9 dB at 37.5 Hz. (3) The split is a Linkwitz-Riley crossover (2 low-pass and 1 all-pass biquad: all-pass = low² + high²), so no notch at the crossover. F6, the busy case (drums 8, bass 8, a drone, room 100 %, hard eighths, a chord of 4 at the edge every 4th): the limiter is under −0.1 dB 1.8 % of the time without, 0.6 % with the speaker sound. The flash was full: `play` was 1.9 KB too big, see ADR 0009 (proposed, on the branch only); `play` now uses 47.3 of 48 KB. The speaker loop has no float compare (checked in the disassembly) |
| M4 | Frederik checks it on the Orba | by hand, see Test session. Not done (dropped after M2) |

## Test session

| Test | Image | What Frederik does | What we read |
| --- | --- | --- | --- |
| 1 | `probe_speaker` (M1) | On the speaker, volume as usual (the saved volume, at most 60). Pads 1 and 2 blink blue: press Vol+ to start. Listen to the tone ladder, 2 s a step: step n lights pad n white (steps 1–8), then pad n − 8 orange (steps 9–13): 40, 50, 63, 80, 101, 127, 160, 202, 254, 320, 403, 508, 640 Hz. Note the LED of the first step that you hear clearly. It ends in DFU; read the status | the step number: fc; `debug[0]` 0 (the speaker), `debug[1]` 13 (all steps) |
| 2 | `play` (M4) | On the speaker. The root at D2: play the Ding, then the band with the bass, then a drone. Press Vol+ and Vol− together briefly to switch the speaker sound off and on (test image only, see Open questions). Plug in headphones while you play, then unplug them. Then the busy case for a minute | `isr_max_cycles` at most 115,200 (the speaker sound counts in `debug[23]`/`debug[28]`, with the limiter); `debug[1]` and `debug[3]` about as in PRD 0016 (ADR 0009). Frederik: do the low notes have a pitch now? Any distortion? A click at the plug? |

After the test, flash `orba` back.

## Decision records

Taken with Frederik, after M2:

- **Drop the speaker sound.** With the band at D2 the low notes distort: the bass and the kick go through the
  rectifier and the clip together and mix to new tones (the intermodulation of open question 1). Fewer harmonics or no
  clip might help, but only after more rounds by ear, with an unsure result. And it cost the last flash: `play` was
  1.9 KB over the 48 KB (304 bytes were free after PRD 0016), which needed ADR 0009 (the main loop with `-Os`).
- **What we learned, for a next try:** a full-wave rectifier alone makes only the even harmonics, so the ear hears the
  octave above; the odd ones need an asymmetric shape (here a clip at 0.8 of the envelope). With the low band at
  −14 dB the limiter acted 0.6 % of the time instead of 1.8 % in the busy case. The speaker range (M1) is still not
  measured; `probe_speaker` on the branch can do it.

Taken with Frederik, before M2:

- **The whole mix.** The handpan, the bass, the drums, the drones, the rain stick and the room all go through the
  speaker sound. If M2 shows that a drone under the bass sounds muddy, we hear it there and come back to this.

Proposed, for Frederik's review:

- **Harmonics on the mix, not more partials in each voice.** PRD 0003, M2 found that a bit more octave and fifth was
  not audible on the speaker. A voice has only 3 partials (ADR 0007), and the drones and the kick have their own
  voices. One step before the limiter covers every low sound with one piece of code. This is the method of
  "virtual bass" processors in small speakers.
- **Measure the speaker first.** fc decides where the harmonics go and what is cut. A guess that is too high cuts
  sound that the speaker plays; a guess that is too low makes harmonics that the speaker cannot play either.
- **Only on the speaker.** Headphones play the low end. Harmonics there would only add distortion.

## Open questions

1. Does the speaker sound apply to the whole mix, or only to the handpan and the bass? Proposal: the whole mix (the
   drones and the kick have the same problem, and it is one place in `audio.c`). The risk: the harmonics of two low
   sounds at once mix to new tones (intermodulation), so a drone under the bass can sound muddy. M2 lets us hear it.
   **Closed:** the whole mix (Frederik).
2. How do we compare on and off on the Orba? Proposal: in the `play` test image only, a short press of Vol+ and Vol−
   together switches the speaker sound (in `orba` it shows the charge level, PRD 0004). The other way: two images,
   flashed one after the other, which makes the comparison harder by ear.
3. Can the speaker play the harmonics at all when fc is high (for example 250 Hz)? Then the 2nd harmonic of D2
   (147 Hz) is lost too, and the pitch comes from the 3rd and 4th only. M1 tells us.
