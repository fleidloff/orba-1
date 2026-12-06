# Experiment PRD 0011: Chromatic mode

- Status: became [PRD 0023](../prds/0023-chromatic-mode.md), after tests 1 to 3 on `feat/exp-0011-chromatic`
- Owner: Frederik
- Builds on: the zig-zag and the scales of [PRD 0003](../prds/0003-handpan-with-9-notes.md), the root D2..D5 of
  [PRD 0014](../prds/0014-third-root-octave.md), the measured inner and outer sensors of
  [experiment PRD 0010](0010-hand-drum.md) (test 1c), the angle from gravity of
  [PRD 0011](../prds/0011-rain-stick.md), the bass walk of [PRD 0021](../prds/0021-bass-with-a-hand-drum.md)
- Touches: `firmware/handpan/chromatic.c` and `chromatic.h` (new: the zone, the tilt), `firmware/handpan/handpan.c` and
  `handpan.h` (scale 8, `handpan_flat`), `firmware/handpan/play.c` (the hooks, the log, the octave flash), `firmware/shared/audio.c`
  (no rain stick in the probe), `firmware/handpan/controls.h` (`ROOT_LOW`, `ROOT_HIGH` moved from `controls.c`),
  `firmware/handpan/Makefile` (test image `probe_chromatic`), `tools/render_chromatic.c` (new), `tools/read_status.py`. All
  of it only with `-DCHROMATIC`: `orba` and `play` stay byte for byte as on main. Only after the experiment: PRD 0003
  (Scales), `orba`

## Problem

The Orba plays 8 handpan scales. Each pad has one note, so a melody can use only the 8 notes of the scale. Frederik
wants to play leads: a major scale and every semitone between, over more than one octave. The concept is in
[Appendix: the concept](#appendix-the-concept-frederik).

Nobody knows yet if a finger hits the inner part of a pad on purpose, and if a tilt for the octave works while you
play. The flash of `orba` has 608 bytes free. So we try it first in a test image.

## Goal

1. Frederik plays a test image and knows if chromatic mode is fun as a lead instrument.
2. The test log shows if the inner and outer zones of a pad are told apart reliably: at most 1 strike in 20 in the
   wrong zone (first guess).
3. The test log shows how far the Orba tilts forward and back while you play, so the tilt octave never changes by
   accident.
4. If yes: a PRD puts chromatic mode on scale 8 of `orba`. If no: this experiment is parked.

## The design (decided with Frederik)

| Decision | Choice | Why |
| --- | --- | --- |
| Place | scale 8 in the scale menu (pad 5), in place of **Phrygian** | Phrygian differs from Kurd (E♭ for E in D) and from Hijaz (F for F♯) by 1 of 8 tonefields, so the least sound is lost. It already is slot 8: no other scale moves, and saved scales 1–7 stay |
| Color | **yellow**, as Phrygian today | Frederik's pick: the scale color table does not change |
| Root | the root of pad 6 (D2..D5), not always C | the root menu and the saved root work as today |
| Outer zone | Ionian (major) from the root, one octave above the Ding, in the zig-zag | the register of the concept (C4–C5) and close to the other scales (A3–A4 in D) |
| Inner zone | the outer note **−1 semitone** (flats) | changed from the concept (sharps): a minor scale is the major scale with ♭3, ♭6 and ♭7, so each of them is an inner strike on the same pad, and the zig-zag stays. Phrygian (♭2) is in reach too |
| Tilt octave | tilt forward or back: one octave down or up, **only in chromatic mode** | more notes for a lead; the 7 handpan scales stay calm |
| What the tilt moves | the 8 pads and "A" (the Ding). The bass, the drones and the saved root stay | the tilt is a reach, not a setting: it never changes pad 6 |

### The notes in D (default root, the Orba level)

| Pad | 4 | 5 | 3 | 6 | 2 | 7 | 1 | 8 | "A" |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Outer | D4 | E4 | F♯4 | G4 | A4 | B4 | C♯5 | D5 | D3 |
| Inner | C♯4 | E♭4 | F4 | F♯4 | A♭4 | B♭4 | C5 | C♯5 | D3 |

- Steps from the Ding: 12 14 16 17 19 21 23 24 (outer), each −1 (inner). Together all 14 semitones from C♯4 to D5.
  Inner on pads 6 and 8 doubles the outer note of the pad before (F♯4, C♯5).
- D minor: pads 4, 5 outer, 3 inner (F), 6, 2 outer, 7 inner (B♭), 1 inner (C), 8 outer.
- "A" has one sensor and no zone: it plays the Ding, as today.
- Tilted back: everything one octave down (Ding D2, pads C♯3..D4). Tilted forward: one octave up (Ding D4, pads
  C♯5..D6).

### The band in chromatic mode

- **A neutral bass (Frederik):** the bass and the walk of PRD 0021 use the steps 1 2 4 5 (0, 2, 5 and 7
  semitones above the Ding), not the Ionian steps. Major and natural minor share these 4 steps; they differ only in
  the 3rd, 6th and 7th. So the bass fits a major and a minor lead (and Dorian, Mixolydian). A fixed major or minor
  band would be wrong half of the time.
  - The patterns play root, fifth and octave; the scale tones −1 and −2 become the 2 and the 4.
  - The walk has 2 roots, the 4 and the 5 (their fifths, the root and the 2, are in the steps). That is the minimum
    `render_drums` checks.
  - `handpan_steps(7)` gives the neutral steps to `bass_key`; `handpan_tune` uses Ionian for the pads.
  - Only a Phrygian lead (♭2 against the bass's 2) rubs a little, on a passing note.
- A note on beat 1 or 3 moves the bass root, as today (PRD 0003, M7). It is the note that sounds: an inner F moves
  the bass to F, not to F♯.
- The drones follow the root, as today. The tilt does not move them.
- The hand drums (pad 4 sounds 2–4) do not use the scale: chromatic mode changes nothing there.

## Feasibility

### Inner and outer zone

- Known (experiment PRD 0010, test 1c): the share of the two outer sensors in the sum of the 3 sensors of a pad
  rises from the centre to the rim: 0.16–0.40 near the centre, 0.57–0.75 in the middle of a pad, 0.95–0.97 at the
  rim. So the inner zone is "near the centre", and the outer zone is the middle and the rim.
- Inner when the outer share is below 0.6 (0.5 before test 1), from the frame that sets the strength. The note starts with
  the second frame, as today, so the zone adds no latency.
- Not known: how reliably a finger lands in the inner zone during a fast run. Pads 3 and 4 led with the inner sensor
  in a slow slide (hardware.md, Pads). Test 1 measures it per pad.
- The inner sensors also see "A" (up to 0.6 of the centre signal). `touch.c` already takes the centre signal off the
  inner sensor for the level; the zone uses the same correction.

### Tilt octave

- Known: `imu_angles` gives pitch from gravity, and the rain stick low-passes its angle (100 ms). The rain stick
  starts above 110°.
- Not known: how far the Orba tilts while you play. hardware.md (IMU) has pitch −55° to +48° and roll −86° to +69°
  while Frederik played, so the ±25° of the concept may trigger by accident. Test 2 logs the pitch while Frederik
  plays, with the tilt octave off.
- Not known: which axis is "forward". The probe takes the pitch of `imu_angles` (from body X) with + = the far edge
  (pads 8 and 1) up. Test 2 checks the axis and the sign.
- First guess: neutral from −25° to +25°, hysteresis 5° (back to neutral below 20°), low-pass 100 ms, the pitch
  measured from flat. The octave applies to the next strike; a ringing note keeps its pitch. Above 70° from flat (on
  the way to the rain stick) the octave holds.
- At the ends of the root range the tilt does nothing past it: no Ding below D2 or above D5 (first guess, see Open
  questions).

### Flash

- `orba` 48,544 bytes, `play` 48,592 bytes, of 49,152. Chromatic mode needs no new scale table entry (it replaces
  Phrygian). `chromatic.c` alone is 488 bytes (-Os; the two atan2 are most of it).
- `probe_chromatic` is `play.c` with `-DCHROMATIC` (as `orba` is `play.c` with `-DDAILY`). With the rain stick it was
  516 bytes over (E2). Without the rain stick (2.1 KB) it is 47,744 bytes: 1,408 free.
- For a PRD later, `orba` needs about 1.1 KB that it does not have (608 free): the rain stick or another feature
  must give way, or the tilt goes.

## Try first: the test image `probe_chromatic`

- **Surface:** `play` as today, scale 8 is chromatic. **No rain stick** (flash): turning the Orba over does nothing.
  The settings are saved as in `play`; scale 8 is Phrygian again after `orba` is back.
- **Zone:** inner when the outer share is below 0.6 since test 1 (`chromatic_inner`), from the frame that sets the strength. The
  centre signal comes off the inner sensor first. A struck note keeps its pitch; the resonance of PRD 0016 follows
  the note that sounds.
- **Tilt:** only with scale 8, play mode (not in setup, not with a hand drum) and while the Orba is less than 70°
  from flat. Opening setup plays the base octave again.
- **Feedback:** on an octave change, the ring flashes 150 ms in the root gauge color of the new octave (blue lower,
  orange back, magenta higher; PRD 0014). The scale menu shows pad 8 yellow, as today.
- **No toggle for the tilt:** test 2 plays in scale 1 (Kurd), where the tilt octave is off but the tilt is logged.
- **Log** (`build/device/log_27.csv`, the format of `play`):
  - a touch (pads 1–9, at the lift): the sensors of the frame that set the strength (`inner`, `o_prev`, `o_next`,
    `center`); with scale 8, `stroke` = 1 inner, 0 outer, and `gesture` = the octave + 1;
  - pad 11, every 250 ms: `first` = the angle from flat (0.1°), `inner` = the tilt (0.1° + 1800), `o_prev` = the
    octave + 1 that plays, `o_next` = the octave + 1 of the tilt angle;
  - pad 12, at each octave change: `first` = the tilt (0.1° + 1800), `second` = the new octave + 1.
- **Status block:** as `play` (latency, loop, audio load); debug[43] and [44] (rain stick) stay 0.
- **End:** Vol+ and Vol− held 2 s, or after 10 minutes. The image goes to DFU (run it on USB), and `read_status.py`
  reads the status block and the log. Run `read_status.py` before flashing `orba` back (`orba` overwrites the log).
- **Image number:** 27 (26 was `probe_drum`).

## Experiment steps

| Step | What | Check |
| --- | --- | --- |
| E1 | host: `render_chromatic` checks the notes, the zone rule and the tilt, and writes runs in D as WAVs; `render_drums` built with `-DCHROMATIC` checks the neutral walk (2 roots) | Frederik listens: are the notes right? Do the highest notes (root D5, up to D7) still sound? |
| E2 | `probe_chromatic` builds, the host checks pass | `make -C firmware/handpan`, all host checks of CLAUDE.md; `orba.bin` and `play.bin` the same bytes as before |
| E3 | test 1, zones, scale 8, root D, flat on a table: on each pad 10 strikes inner, then 10 outer, slow, pads 4, 5, 3, 6, 2, 7, 1, 8; then a fast run up D minor and back, 3 times | the log: the outer share per zone and pad, the threshold, the error rate (goal: at most 1 in 20) |
| E4 | test 2, tilt: scale 8, flat on a table, 10 inner strikes on each of pads 4, 5, 6, 2, 8 (not struck inner in test 1); then scale 1 (Kurd, tilt octave off), 3 minutes on the lap and 3 in the hand; then scale 8, the far edge (pads 8 and 1) up 3 times, down 3 times, slowly (the run ends after 10 minutes) | the log: the zones of those pads; the pitch range of normal play against the tilts on purpose; the axis and the sign; the threshold |
| E5 | the zone and tilt thresholds from E3 and E4, rebuilt; the E3 log replayed in `render_chromatic` | the replay gives the right zones |
| E6 | test 3, feel and the band: scale 8, the Orba in the hands as usual, drums and bass on, 5–10 minutes of free play with the tilt octave; Frederik notes each octave change he did not want | how it felt (Frederik); the tilt range while playing; octave changes by accident; audio load with the band (limit 40 %) |
| E7 | decision with Frederik | a PRD, or parked |

## Options considered

- **Inner zone at the strike only (chosen):** the zone is fixed with the second frame. For: no latency, simple. Against:
  no slide from outer to inner for a bend.
- **Slide inward bends a semitone:** the concept mentions "sliding". For: expressive. Against: a held finger damps
  the note after 400 ms (PRD 0003), and the pitch must glide while the sensors move. A later step.
- **Tilt octave in all scales:** more notes everywhere. Against: an accidental tilt spoils a calm handpan session.
  Not taken (Frederik).
- **Tilt moves only the pads:** the Ding stays the home tone. Not taken: Frederik wants "A" to move with the pads.
- **Expressivity of the concept** (distance to filter, pressure to aftertouch, gyro shake to vibrato): out of this
  experiment. Distance is the zone now; there is no pressure sensor (contact area only); vibrato by shake belongs to
  [experiment PRD 0005](0005-tilt-and-roll-gestures.md).
- **Band key fixed to major or minor:** one of them is wrong for every other lead. Not taken.
- **Band follows the lead's third:** the most musical, but the band may change key mid-bar, one wrong inner strike
  flips it, and it costs flash. A later step if the neutral bass is too plain.
- **A major/minor toggle in the scale menu:** again a fixed setting you must remember. Not taken.
- **Chromatic as a new 9th scale:** the scale menu has 8 pads. Not possible without a second page.

## Risks

- The inner zone is small. A fast run may land in the wrong zone, and a wrong semitone sounds bad, worse than a
  wrong timbre.
- A pad struck while "A" is held or ringing reads more inner (the centre signal on the inner sensor).
- The tilt octave changes by accident while you play (the roll reached −86° and +69° in PRD 0011).
- At root D5 the pads already reach D7 (2.3 kHz), an octave above the other scales. Tilted forward, they would
  reach D8 (4.7 kHz) and the Ding D6. Tilted back from root D2, the Ding is D1 (37 Hz): not heard on the speaker.
  Hence the limit at D2..D5 for the Ding.
- Flash: `probe_chromatic` fits only without the rain stick; the later PRD must find about 1.1 KB in `orba` (608
  free).
- The high notes are quiet: the handpan voice gets quiet above about E5 (E1: at root D5 the top note D7 peaks at
  −44.8 dBFS, the lowest pad at −30.6 dBFS; at root D, pad 4 at −22.9 dBFS).
- Saved scale 8 (Phrygian) becomes chromatic after the update, without a warning.

## Open questions

1. The tilt at the ends of the root range: no change past D2..D5 for the Ding (first guess), or let the pads go one
   octave further while the Ding stays?
2. The neutral angle: flat (first guess), or the angle when chromatic mode is picked?
3. Does the tilt octave reset to neutral when you leave chromatic mode or open a menu? (Built: yes, it is not saved,
   and it comes back in play mode while the Orba is still tilted.)
4. Is the octave flash on the ring enough feedback, or does each octave need a short motor pulse too?
5. Should an inner note look different on the LEDs (for example the pad lit at half), to learn the zones?
6. Does the neutral bass sound too plain? If yes, a later step: the band follows the lead's third (pad 3 inner = minor,
   outer = major).
7. Which way is "up"? Answered in test 2: tilted toward the player (the far edge up) = one octave up, away = one down (Frederik: "That is fine").

## Test session

| Step | Result |
| --- | --- |
| E1 | `render_chromatic`: all checks pass (notes at roots D, F, D2, D5; Kurd unchanged; the neutral steps; pad 4 inner sounds C♯4; the zone rule with the test 1c shares and with "A" held; the tilt hysteresis; the angle). At root D5 the top note D7 peaks at −44.8 dBFS (pad 4 at root D: −22.9 dBFS): quiet, but it sounds. `render_drums -DCHROMATIC`: all checks pass, scale 8 has 2 walks. WAVs in `build/host/chromatic/`: `d_major_outer`, `d_minor`, `d_chromatic_run`, `d_minor_tilt_down`, `d_minor_tilt_up`, `d5_major_top`. Frederik listened: "sounds right" |
| E2 | `probe_chromatic.bin` 47,744 bytes (1,408 free) without the rain stick; with it 516 bytes over. `orba`, `orba_fault`, `orba_hang`, `play`, `m4`, `m5`, `probe_pads` the same bytes as on main. All 12 host checks of CLAUDE.md pass |
| E3 | test 1, on a table, 106 s. Frederik played a D major run, then D minor runs up and down, not the slow 10 + 10 per pad: pads 4, 5, 6, 2 and 8 were never struck inner on purpose (test 2 does it). 79 strikes in chromatic mode, 2 in the wrong zone (2.5 %, goal 5 %): pad 7 read 0.51 (inner meant, the threshold 0.5 too low); pad 8 read 0.30 and was struck again outer 400 ms later (a miss of the finger). Outer share: inner strikes 0.14–0.48, outer 0.70–0.98. Tilt −5.4° to +0.5°, no octave change. Touch to sound 4.2 ms on average, 7.6 ms at most; loop 1.7 ms; audio load 22.9 % (no band). Frederik: "It feels good but my muscle memory is not there yet to play fast. But this is exactly how I thought it would be" |
| E5 (zones) | threshold 0.5 → 0.6, the middle of the gap 0.48–0.70; `tools/chromatic_data.h` holds the 79 strikes of test 1, `render_chromatic` replays them: 79 of 79 in the zone played (the pad 8 miss counts as inner: the finger was near the centre). `probe_chromatic.bin` 47,748 bytes |
| E4 | test 2, 182 s. Zones: 10 inner strikes on each of pads 4, 5, 6, 2, 8, all 50 inner (outer share 0.15–0.48). Then about 35 s of free play (tilt −3.5° to +13.1°, no octave change), not the 3 + 3 minutes on the lap and in the hand: the tilt range of normal play is still not measured. Then 100 s of play with the tilt: 13 octave changes, each past ±25° and back below ±20°, in the order up, back, down, back; 267 strikes, 137 at the root octave, 92 one up, 38 one down. Tilt up to +46.6° and −38.1°, angle from flat up to 71.7°. Direction: + (the Orba tilted toward the player, the far edge up) = one octave up, as built. Touch to sound 4.0 ms on average, 5.5 ms at most; loop 1.7 ms; audio load 22.0 % (no band). The log keeps the zone of the last note strike: a menu tap shows the zone before it. Frederik: "It feels surprisingly good with the tilting. You basically tilt the Orba to you for an octave up and away from you for octave down. That is fine. Tilting to you feels more natural and octave up is mostly more important for melodies" |
| E6 | test 3, in the hands, drums and bass on, 137 s (not 5–10 minutes). 230 strikes, 67 inner (a minor lead); 143 at the root octave, 49 one up, 38 one down. 6 octave changes: once up and straight down in one swing (67–68 s: the up octave for under 1 s on the way), then down, back, up, back. Tilt −31.5° to +52.3°: 377 of 499 samples within ±10°, 4 between 10° and 20°, the rest past ±30° (on purpose): normal play and a tilt on purpose lie far apart. The bass moved 44 times. Audio load (the slowest block of each part) 32.2 % of 40 %, handpan part up to 42,311 cycles; touch to sound 4.1 ms on average, 5.8 ms at most; loop 1.9 ms. Frederik: "It feels just right. Let's move it to a PRD" |
| E7 | decision: keep. A PRD puts chromatic mode on scale 8 of `orba` |

## Appendix: the concept (Frederik)

From `orba_lead_concept.md` ("Handpan Zig-Zag Chromatic Lead Concept"), in short:

- A 3-octave, chromatic lead instrument. The outer ring is a major scale in the handpan zig-zag; the inner ring (near
  the centre) is +1 semitone.
- The zig-zag of the concept is ours: pad 4 root, then 5, 3, 6, 2, 7, 1, 8 (the octave). The concept draws pad 4 at
  the bottom centre; on the Orba it is at the bottom right (PRD 0003, Layout).
- In C: outer C4 D4 E4 F4 G4 A4 B4 C5, inner C♯4 E♭4 F4 F♯4 G♯4 B♭4 C5 C♯5.
- Octaves by tilt: pitch below −25° one octave down, above +25° one octave up, ±5° hysteresis.
- Expressivity: distance from the centre to filter, pressure to aftertouch, gyro shake to vibrato (±50 cents), tap
  strength to level.
- Changed with Frederik: the inner ring is −1 semitone (flats), not +1; the root is the root of pad 6, not C; the tilt only in chromatic mode and not saved; the
  expressivity mapping is not in this experiment.
