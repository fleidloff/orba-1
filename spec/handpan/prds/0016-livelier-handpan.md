# PRD 0016: A livelier handpan: resonance, strike variation and pitch glide

- Status: done, checked by Frederik on the Orba, on `feat/prd-0016-livelier-handpan`. The audio load
  was at 39.0 % of the 40 % budget in test 2; with the fast path for the voices that nothing drives, 35.7 % (test 3)
- Owner: Frederik
- Changes: [PRD 0007](0007-handpan-sounds.md): "Tremolo, vibrato or any other modulation" is out of scope there; the
  pitch glide of this PRD is a modulation at the strike only, so PRD 0007 points here
- Touches: `firmware/handpan/handpan.c`, `firmware/handpan/handpan.h`, `tools/render_handpan.c` (new checks, new WAVs, the FNV
  hash of sound 1), PRD 0007

## Problem

The handpan sounds nice, but a little like a machine:

1. **Each note rings alone.** On a real handpan, a strike makes the other tonefields ring softly when one of their
   partials matches a partial of the struck note. A strike on the Ding makes its octave and its compound fifth ring
   with it. Today only the knock on the side does this (`side_knock` in `handpan.c`: the Ding, the fifth and the
   octave ring at 0.25 × the knock strength). A strike on a pad does not.
2. **The same tap gives the same sound.** Two strikes with the same strength and the same position render the same
   waveform. A hand never hits a tonefield twice in the same way: the contact point and the contact time change a
   little. Fast repeats on one pad sound like a sample that repeats.
3. **The pitch is constant from the first sample.** A hard strike on steel makes the tonefield go a little sharp for a
   short time. The pitch then settles on the tuned note. This gives a hard strike its "ping". Today a hard strike has
   only more level and a narrower mallet pulse.

## Goal

1. A strike makes the related notes ring softly under it, as on a real handpan.
2. Repeated strikes with the same strength sound a little different each time, but always in tune.
3. A hard strike starts a little sharp and settles on the note. A soft strike has no audible glide.

## Users

| User | Wants |
| --- | --- |
| Frederik | a handpan that sounds more like the real instrument and less like a sample player, with no change to how he plays it |

## User stories

1. I strike the Ding (D3, Kurd, the handpan sound) and lift. Under its ring I hear D4 and A4 bloom softly. The
   room sounds fuller, but no note sounds as if I struck it.
2. I leave a finger on D4 and strike the Ding. D4 stays silent: my finger damps it, as on a real tonefield.
3. I pick the kalimba (pad 4 menu) and strike the Ding. Nothing else rings: the kalimba's partials match no other
   note. With the handpan, the steel pan or the guitar, the octave rings with it.
4. I tap one pad 8 times with the same strength. Each strike sounds a little different, like a hand. No strike
   sounds out of tune, too loud or too soft.
5. I strike a pad hard. The note has a short "ping" and settles on its pitch in a fraction of a second. A soft tap
   sounds as before.
6. I play the busy case (drums 8, bass 8, a drone, room 100 %, chords). Nothing distorts and nothing stops.

## Scope

### In scope

- Resonance between the 9 notes of the handpan, for every sound, from strikes on the pads and on "A".
- A small random change of each strike: the level of each partial, the mallet width and the level.
- A pitch glide at each strike: its size grows with the strength.

### Out of scope

- A dial or a menu for any of the three. They are always on, with fixed values set by ear (as the room level and
  the tak).
- Resonance from the bass, the drums, the drones or the rain stick. They are other instruments.
- A resonance that sets off another resonance. Only a played strike makes notes resonate.
- The knock on the side (`side_knock`): it stays as it is.
- More than 3 partials per voice ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md), PRD 0007).
- A change of pitch for a whole strike (detune). A handpan is tuned: a strike changes its timbre, not its note. The
  only pitch change is the glide of F7.
- Vibrato, tremolo or tilt: [experiment PRD 0005](../experiment-prds/0005-tilt-and-roll-gestures.md).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | When a pad or "A" strikes a note, each other handpan note whose fundamental or a partial is within 15 cents of a partial of the struck note resonates: it rings at that frequency, softly. With the handpan sound and Kurd at D3 this is: the Ding makes D4 (its octave) and A4 (its compound fifth) ring; A3 makes A4 (its octave), E4 (E4's octave is A3's compound fifth) and the Ding (the Ding's compound fifth is A3's octave) ring; D4 and A4 make the Ding ring. |
| F2 | The resonance level follows the strength of the strike and the level of the matching partial: its peak is 0.25 times (−12 dB) the peak of the partial that drives it (0.35 in test 1: "probably too much"). Measured with the handpan sound, struck hard in the middle: the Ding makes D4 ring 27 dB under the Ding; D4 makes the Ding's octave ring 15 dB under D4 (the same pitch as D4: it lengthens D4, the fundamental drives it). |
| F3 | A resonating note starts without an audible attack of its own: it must not sound like a second strike. |
| F4 | A note that a finger damps (held 400 ms or more) does not resonate while the finger stays. A resonance never undoes a damp or a choke. A choke ("A" opens setup mode) also ends the notes that ring only because the choked note drives them: setup mode opens in silence. |
| F5 | Only matching partials ring. A note that resonates through its octave partial (it is an octave below the struck note) does not make its fundamental ring. |
| F6 | Each strike changes, at random and independently: the level of each partial by up to ±0.5 dB, the mallet width by up to ±3 %, the level of the strike by up to ±0.25 dB (after test 1, Frederik: "super subtle"; the dynamics come from the player). The frequencies do not change. |
| F7 | Each strike starts sharp by g × strength² cents and glides to the tuned pitch with a time constant of t ms (proposal: g = 12, t = 40). All 3 partials glide by the same ratio. A strike with strength 0.3 or less glides by about 1 cent or less: not audible. |
| F8 | F1–F7 apply to all 8 sounds with the same values. F6 and F7 apply to the bass too (it uses the same voice); F1–F5 do not (the bass does not resonate and makes nothing resonate). Through F1 the sounds differ by themselves. Measured, the Ding struck hard in D Kurd, all resonance against the Ding: guitar −16 dB, steel pan −19 dB, handpan −22 dB, santur −24 dB; the singing bowl, the bell, the kalimba and the marimba do not resonate there (the marimba's 1 : 4 : 10 can match two octaves up in other scales or roots). |
| F9 | The audio interrupt stays at or under 40 % in the busy case: `isr_max_cycles` at most 115,200 ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). |
| F10 | The variation uses its own random state, so the drums, the drones, the rain stick and the timing of the bass render as before, bit for bit (the bass sound changes by F8). The host check of the handpan stays deterministic (`handpan_init` sets the seed). The size of the render calls does not change the sound (`tools/render_drums.c`: chunks of 64 against 37 samples). |
| F11 | `tools/render_handpan.c` checks F1–F7 and fails if one breaks: the resonance level and the matching notes (F1, F2, F5); no resonance on a damped note (F4); 8 strikes at the same strength differ and stay within the ranges of F6; the measured glide at strength 1 and at 0.3 (F7). The FNV hash of sound 1 changes to the new render (it guards the sound against unplanned changes). |
| F12 | PRD 0007 "Out of scope" (modulation) points to this PRD. |
| F13 | No resonance loop: only a silent note, or a note that rings by resonance alone, resonates; a strike ends what drives its own note. Two struck notes never drive each other. (Test 1: struck notes that share a frequency drove each other, a loop that held the sound up to 27 dB above its natural ring-out and then stopped at once; Frederik heard it as feedback.) `tools/render_handpan.c`: the Ding and D4 struck together render as each alone, added. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | On the Mac: WAVs in `build/host/handpan/`. Resonance: `resonance_ding_on.wav` against `resonance_ding_off.wav` (the Ding struck hard, a finger on every other note), `sound_1_handpan.wav` … `sound_8_guitar.wav` (melody, chord). Variation: `variation_pad4.wav` (pad 4 struck 8 times at 0.6). Glide: `glide_hard_then_soft.wav` (the Ding and D4, 4 hard, then 4 soft). Built with the proposals only (g = 12); other values on request | Frederik picks the values by ear (F2, F6, F7). **Done.** Frederik: "Sound good. Not spectacular, but good." The proposals stay for test 1 |
| M2 | F1–F12 in `handpan.c`, the checks in `tools/render_handpan.c` | the project's checks pass; `make -C firmware/handpan` builds. **Done:** all host checks of CLAUDE.md pass, the firmware builds; each of the three, set to 0, fails its check |
| M3 | Frederik checks it on the Orba | by hand, see Test session. Tests 1 and 2 done |

## Decision records

Proposed, for Frederik's review:

- **Resonance by matching partials, not by a fixed list of intervals.** It is how the real instrument works, and
  each sound gets its own resonance from its own partials. A fixed "octave and fifth" list would also make the bell
  and the kalimba resonate, which their partials do not support.
- **Always on, no setting.** The three changes make the same instrument sound more real; nobody wants them off. A
  setting would need a pad or a menu, and the menus are full.
- **Variation in timbre and level only, never in pitch.** A tuned instrument plays the same note at each strike. The
  pitch change of a real strike is the glide (F7), which is not random.
- **After test 1:** the glide stays as it is (Frederik: "phenomenal and feels super natural"). The
  variation is now super subtle: the Orba is expressive, the player makes the dynamics. The resonance is 3 dB
  lower, and no note that rings from its own strike resonates (F13).
- **Resonance by coupling (candidate B), not by a soft strike (A).** Claude, not rendered as A/B: A
  cannot meet F5 for a note below the struck note (a strike rings its fundamental), and its pulse is an attack (F3).
  B meets F3 and F5 by itself, and its level follows the source as it rings. If B sounds wrong, A is the fallback.
- **The bass changes too.** The bass uses the same voice (`handpan_voice_strike`, PRD 0003: "one instrument"), so F6
  and F7 apply to it. Its strength already changes by ±8 % (`bass.c`). Confirmed by Frederik.

## Open questions

1. Resonance: candidate A or B (see Technical notes)? A is the smaller change; B is the physical model. Proposal:
   render both in M1 and pick by ear. If A sounds like a second strike (F3), B. **Closed:** B (see
   Decision records), for Frederik's review by ear.
2. Does the bass get the variation and the glide (F6, F7)? Proposal: yes, it is the same instrument. The other way
   is a flag in `handpan_voice_strike`. **Closed:** yes, the bass too (Frederik).
3. F4 needs to know that a finger still damps a note. Today `handpan_damp` is a single event, and the handpan does
   not know when the finger lifts. Proposal: a damped note stays out of the resonance until its next strike. A note
   that was damped and released then does not resonate; it is silent anyway, so this is probably not audible. If
   Frederik hears it, `play.c` reports the lift too.

## Technical notes

- **Built.** `handpan_voice_render` renders each partial on its own; a note writes each partial's
  block to `keep` (9 × 3 × 64 floats, 6.9 KB of RAM), and a driven partial adds `drive_k` × the block of its source
  (the block before, or the same block when the source renders first). `resonate` runs in the audio interrupt at a
  played strike: 8 notes × 9 partial pairs, compared by multiplication (no division; each note keeps its `hz` from
  `handpan_tune`). The gain `drive_k` comes from the two time constants (see the comment at `resonate`). A silent
  note that resonates gets the current sound and tuning, from rest, in the middle (no position). The glide steps
  every 64 samples of the voice's own time, not per render call. After test 1 (F13): `resonate` skips a note
  that rings from its own strike, and `start` clears the drives into the struck note. Two notes that drive each
  other form a loop with a gain of about RESONANCE² (2 + r + 1/r) at their shared frequency (r: the ratio of their
  time constants); with several struck notes these loops held the sound. After test 2 (39.0 % load): a voice that
  drives nothing and is not driven (the bass, most struck notes) renders its 3 partials in one loop again
  (`render_fused`, as before PRD 0016); a note writes `keep` only while another note reads it. The sound is the same:
  a busy melody in all 8 sounds with the bass, against the render before, differs by at most 7.5e-08 (134 dB under
  the peak: the order of the additions); new hash.
- **Candidate A (a soft strike).** At a played strike, each matching note gets a soft strike, like `side_knock`
  does: `start` with strength 0 and a low `vel`. The pulse of a soft strike is about 2.4 ms wide; it starts at the
  same time as the struck note, which may hide it. F5 limits A to notes above the struck note: a soft strike of a
  lower note would ring its fundamental too.
- **Candidate B (coupling).** The matching partial of the struck note drives the matching mode of the other note,
  sample by sample, at a small gain (one block late is fine: 1.33 ms). The resonance then grows and fades with the
  source, with no attack, and works up and down (F3, F5 for free). Cost: one multiply-add per coupled mode and
  sample, and a coupled note renders while its source rings. **Built.**
- **Load.** All 9 notes ringing at once is already possible today (handpan peak 11.5 %, busy case 30.6 % in PRD
  0007 test 1), so the resonance makes this case more frequent, not worse. Not measured on the Orba yet: the per-partial loops
  write `keep` and read `drive`, and `resonate` adds work at each strike; test 1 measures it. The glide recomputes the coefficients of
  the 3 modes of each gliding voice once per block (`m_cos`, as `mode_set`), for about 4 t (160 ms) after a strike.
  The variation runs only at the strike. In the per-sample loops, use integer counters and no float compares: on the
  M7 each float compare costs a `vmrs` and a branch (found in PRD 0008).
- **The glide in a two-pole mode.** A new `c` (and `a1 = 2 r c`) once per block moves the frequency while the ring
  goes on. For a change of a few cents the jump in amplitude is far below hearing. `g` matters only during the
  pulse.

## Test session

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin` (Vol+ held at power-on for DFU). After the test,
flash `build/fw/orba.bin` back.

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `play` | M3 | On the speaker, the handpan sound, Kurd at D3. Strike the Ding and lift: do D4 and A4 bloom under it? Leave a finger on D4, strike the Ding: D4 stays silent. Tap one pad 8 times at the same strength: each a little different, none out of tune? Hard strikes against soft: a "ping" on the hard ones only? Try the kalimba and the steel pan. Then the busy case: drums 8, bass 8, a drone, room 100 %, many notes and chords. End with both volume buttons and read the status | `isr_max_cycles` at most 115,200 (40 %); `debug[19]` above 5 % (the band ran); no errors. Frederik: more like a real handpan, or a list of what to change **Done** (165 s, ended by the buttons): no fault, no restart, no audio, I2C or CapSense error. `isr_max_cycles` 104,792 (36.4 %, under 115,200; PRD 0007 test 1: 30.6 %); the slowest block: drums and bass 12.9 %, ambience 2.2 %, handpan 12.0 %, room 8.4 %, limiter 0.8 %; the handpan at most 15.3 % (PRD 0007: 11.5 %). The band ran (`debug[19]`). Frederik: the glide "phenomenal and feels super natural"; the variation can be "super subtle" ("if I want variations, I can play harder or softer"); the resonance "probably too much", and once, before the busy case, it seemed to make a feedback. Changed: F2, F6, F13 |
| 2 | `play` | M3 | As test 1, after the changes. Play a melody with chords for a minute and stop: the sound rings out as the notes do, no hum that holds and then stops. Strike the Ding and lift: do D4 and A4 still bloom, softer? Tap one pad 8 times: only a trace of difference. Hard strikes: the glide as in test 1. Then the busy case. End with both volume buttons and read the status | `isr_max_cycles` at most 115,200 (40 %); `debug[19]` above 5 %; no errors. Frederik: no feedback; the resonance level; the variation **Done** (148 s, ended by the buttons): no fault, no restart, no audio, I2C or CapSense error. `isr_max_cycles` 112,228 (39.0 %, under 115,200 but only 1 point of margin); the slowest block: drums and bass 15.1 %, ambience 2.1 %, handpan 12.5 %, room 8.4 %, limiter 0.8 %; at most drums and bass 18.1 % (PRD 0007: 13.6 %), ambience 3.7 %, handpan 13.1 %, room 8.7 %, limiter 0.9 %. The band ran (`debug[19]`). Frederik: "Feels very good. The changes are subtle yet very useful. The playing feels natural. With the resonance, I think I need less of reverb and that's good." PRD done. The bass now renders through the per-partial loops of `handpan_voice_render` (the keep store, the glide steps): that raised the drums and bass part; a fused loop for a voice with no drive and no keep would win it back |
| 3 | `play` | F9 | After the fast path. As the busy case of test 2: drums 8, bass 8, a drone, room 100 %, many notes and chords, for about 2 minutes; end with both volume buttons and read the status. Nothing should sound different | `isr_max_cycles` clearly under 112,228 (test 2); the drums and bass part back near 13.6 % (PRD 0007); `debug[19]` above 5 %; no errors **Done** (98 s, ended by the buttons): no fault, no restart, no audio, I2C or CapSense error. `isr_max_cycles` 102,775 (35.7 %; test 2: 39.0 %, PRD 0007: 30.6 %); the slowest block: drums and bass 9.7 %, ambience 2.3 %, handpan 14.4 %, room 8.4 %, limiter 0.8 %; at most drums and bass 14.6 % (test 2: 18.1 %), ambience 3.8 %, handpan 14.4 %, room 8.7 %, limiter 0.9 %. The band ran (`debug[19]`). The handpan is now the largest part: the notes that resonate or drive still use the per-partial loops |
