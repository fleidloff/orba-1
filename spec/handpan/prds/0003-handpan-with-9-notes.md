# PRD 0003: Handpan with 9 notes

- Status: done, checked by Frederik. M1 to M11 ([Test session](#test-session)); touch-to-sound about
  4 ms, 5.4 ms at most; audio interrupt 33.6 % with everything playing (test 21). Next:
  [PRD 0004](0004-daily-use-power-and-lifecycle.md). Builds on
  [PRD 0002](0002-learn-the-rest-of-the-hardware.md)
- Owner: Frederik
- From: Frederik's specification "Orba Handpan Firmware v2.0, 9-note architecture",
  [experiment PRD 0001](../experiment-prds/0001-secret-hang-drum-mode.md) (secret hang drum mode)
- Changes: replaces the metronome controls ([experiment PRD 0002](../experiment-prds/0002-metronome-controls.md),
  parked). The product goal of [PRD 0001](0001-own-firmware-on-the-orba-1.md) (an acoustic metronome) becomes a
  handpan with accompaniment
- Touches: `firmware/handpan` (new: handpan voice, bass, drum patterns, ambience, reverb and delay, dial, bump,
  settings), a host render tool next to `tools/render_drums.c`, `spec/handpan/docs/architecture.md`

## Problem

Our firmware plays one fixed groove at a fixed tempo. The pads only light their LEDs. Frederik wants an instrument
for a calm flow: a handpan that sounds the moment he touches it, drums and bass that follow him, natural ambience
and a room sound. The Orba has no display, so every setting must work by touch and show on the LEDs.

## Goal

1. The 8 pads and the center "A" are a 9-note handpan. A note sounds the moment you touch it. How you touch it
   (strength, how long you stay on the pad, position on the pad) shapes the sound. A knock on the body plays the shell.
2. Hold "A" and touch a pad to set the drums, the bass, the ambience, the scale, the root, the tempo and the room
   sound. The LEDs show the value. The drums or the bass on is the band ([PRD 0009](0009-pad-layout-without-play.md)).
3. Drums and bass play along and follow what you play.
4. The Orba starts with your last settings: scale, root, tempo, room sound and vibration level. It starts quiet: the
   drums, the bass and the ambience come back off, with their last picks (PRD 0009).
5. A natural ambience (rain, water drops, the sea, a fire …) can play under the handpan.

## Users

| User | Wants |
| --- | --- |
| Frederik | a meditative instrument he plays without looking at a menu |

## User stories

1. I touch a pad. I hear a handpan note at once.
2. I strike a pad softly, then hard. The soft note is quiet and round, the hard note is loud and bright.
3. I strike a pad and leave my finger on it. The note fades fast, like a damped tonefield. When I lift at once, it
   rings.
4. I strike a pad in the middle, then at its edge. The edge sounds brighter, with more overtones.
5. I knock on the side of the Orba. I hear a short metallic thump, and the Ding rings softly, like a hit on the shell
   of a handpan.
6. I touch "A". I hear the low Ding and it rings out.
7. I hold "A" and touch pad 1. The Ding stops at once, and the drums turn on.
8. The Orba is quiet. I hold "A" and tap pad 1. The drums start at once; my tap is beat 1 (PRD 0009).
9. I hold "A", touch pad 8 and move my finger around the ring. The room gets bigger, and the LEDs show how much.
10. I hold "A" and tap pad 3 (PRD 0009). The last ambience fades in under my playing. I tap pad 1: the rain crosses over.
    Tapping pad 1 again fades it out ([PRD 0006](0006-menu-entry-toggles.md)).
11. The drums and the bass play. I hold "A" and tap pad 1, then "A" and pad 2. The band is silent (PRD 0009: no
    panic stop).
12. I turn the Orba off and on. My scale, root, tempo, room sound and vibration level are still there. It starts
    quiet; "A" + pad 1 brings back my last drum pattern (PRD 0009).

## Layout

The numbers are the printed labels (1 DRUM, 2 BASS, 3 CHORD, 4 LEAD, 5, 6 REC, 7 BPM, 8 OCT). They lie in order 1 to 8
clockwise around "A", seen from the top (PRD 0002, M6, and Frederik). The drawing puts pad 1 at the top
right, as the spec does.

**The notes lie in a zig-zag, like on a real handpan** (Frederik): the lowest tonefield on pad 4 (bottom right, near
the player), then alternating sides up to the highest on pad 8 (top left). Scale note 1 (lowest) to 8 (highest):

| Scale note | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Pad | 4 | 5 | 3 | 6 | 2 | 7 | 1 | 8 |

```
              [ 8: A4 ]   [ 1: G4 ]
         [ 7: F4 ]             [ 2: E4 ]
                      ( A )
         [ 6: D4 ]   (DING D3) [ 3: C4 ]
              [ 5: B♭3 ]  [ 4: A3 ]
```

The menus still go by the printed label: in a menu, pad k picks scale or pattern k.

## Play mode ("A" not held)

| Input | Role | Note in D Kurd 9 (default) |
| --- | --- | --- |
| "A" (center) | Ding: the scale root, one octave below the root of the tonefields | D3 |
| Pad 1 | scale note 7 | G4 |
| Pad 2 | scale note 5 | E4 |
| Pad 3 | scale note 3 | C4 |
| Pad 4 | scale note 1 (the lowest tonefield) | A3 |
| Pad 5 | scale note 2 | B♭3 |
| Pad 6 | scale note 4 | D4 |
| Pad 7 | scale note 6 | F4 |
| Pad 8 | scale note 8 (the highest) | A4 |
| Vol+ / Vol− | volume, 5 % a press. Held alone: the volume keeps changing after 400 ms, 5 % every 100 ms, so holding Vol− goes down to 0 (Frederik; built in M10). Both held: no repeat (the end gesture of the test image) | |
| Knock on the body | bump: a shell thump, the Ding rings softly ([Bump](#bump-a-knock-on-the-body)) | |

The scale sets the 8 tonefields as steps from the Ding ([Scales](#scales)). The root moves all 9 notes.

## Scales

8 scales, each with its own color, from bright to dark ([PRD 0028](0028-simpler-handpan.md)). The 8 tonefields go up
the scale from the fifth above the Ding, as in D Kurd 9.
The notes below are for the root D, in scale order: note 1 (lowest) to 8 (highest). They sit on the pads in the
zig-zag of [Layout](#layout): note 1 on pad 4, 2 on 5, 3 on 3, 4 on 6, 5 on 2, 6 on 7, 7 on 1, 8 on 8.

| # | Scale | Steps from the Ding | Scale notes 1–8 in D |
| --- | --- | --- | --- |
| 1 | Mixolydian ([PRD 0028](0028-simpler-handpan.md)) | 1 2 3 4 5 6 ♭7 | A3 B3 C4 D4 E4 F♯4 G4 A4 |
| 2 | Dorian | 1 2 ♭3 4 5 6 ♭7 | A3 B3 C4 D4 E4 F4 G4 A4 |
| 3 | Celtic minor | 1 2 ♭3 4 5 ♭7 | A3 C4 D4 E4 F4 G4 A4 C5 |
| 4 | Kurd (default) | 1 2 ♭3 4 5 ♭6 ♭7 | A3 B♭3 C4 D4 E4 F4 G4 A4 |
| 5 | Equinox | 1 2 ♭3 5 ♭6 ♭7 | A3 B♭3 C4 D4 E4 F4 A4 B♭4 |
| 6 | Akebono | 1 2 ♭3 5 ♭6 | A3 B♭3 D4 E4 F4 A4 B♭4 D5 |
| 7 | In (Miyako-bushi) | 1 ♭2 4 5 ♭6 | A3 B♭3 D4 E♭4 G4 A4 B♭4 D5 |
| 8 | Hijaz | 1 ♭2 3 4 5 ♭6 ♭7 | A3 B♭3 C4 D4 E♭4 F♯4 G4 A4 |

The steps are from memory. M1 renders every scale, and Frederik checks them by ear.

## Touch and sound

On a real handpan, how you strike changes the sound. The CapSense gives a value for each sensor in every frame, not
only on and off. Three features of a touch shape the handpan voice. A note is 3 decaying partials: the fundamental,
the octave and the fifth above the octave ([experiment PRD 0001](../experiment-prds/0001-secret-hang-drum-mode.md)).

| Feature | How the firmware finds it | What it changes |
| --- | --- | --- |
| **Strength** | the larger signal of the first 2 CapSense frames of the touch, scaled from 100 (0) to 310 (1): real taps gave 102–336, 80 % within 142–286 (M4). The level follows strength², so the soft tenth of taps sounds about 20 dB below the hard tenth | the level, and how much octave and fifth sound. A soft strike is quiet and round, a hard strike is loud and bright |
| **Hold** | the finger stays on the pad for 400 ms or more. A hard tap stays up to 335 ms, so a tap never counts as a hold | a note you lift from rings. A finger that stays damps it, like a finger on a real tonefield |
| **Position on the pad** | the balance between the 3 sensors of the pad: one inner sensor, two outer sensors along the ring (hardware.md, Pads) | the mix of the partials: the middle of the pad is round, the edge brings out the octave and the fifth |

- The note starts with the second frame of a touch (2.2 ms after the first on average), and the larger of the two
  frames sets the strength. The first frame alone was a median 65 % of the touch peak, at worst 28 %; the larger of
  two frames a median 93 % (M2 log). Touch-to-sound stays under 10 ms (F2).
- A capacitive sensor sees contact area, not force. A light rest (304) and a firm press (328–344) differ by about
  10 % only, and a hard tap reaches 336–360 (PRD 0002, M6). So the firmware damps by the hold time, not by
  pressure.
- When the hold starts, the note fades fast: silent in about 150 ms (Frederik: fine, M3).
- "A" has one sensor: strength and the hold work, position does not.
- Position: the difference of the two outer sensors over the sum of all three. At an edge one outer sensor gives
  about 100 and the other about 5, with the inner sensor low; in the middle the inner sensor is high (65–197, M2 log).
- The level of a pad is its larger outer sensor, or its inner sensor minus the center signal: the inner sensors also
  see a touch on "A" (up to 0.6 of the center signal), the outer sensors do not.
- **Seams:** a finger between two pads reaches the facing outer sensors of both. The pad with the stronger facing
  sensor plays, the other stays silent (M2: an edge tap on pad 1 played pad 8 or pad 2 too, 3 of 90 touches). Two
  fingers on two pads play both.
- The edge moves the sound from the fundamental to the octave and the fifth, and the strike is sharper. On the
  speaker, a bit more octave and fifth alone was not audible (M2).

## Bump: a knock on the body

On a real handpan, a hit on the shell between the notes gives a short metallic thump. The shell then makes the Ding
and the near tonefields ring softly. The bump does the same: knock on the side of the Orba with your hand.

- **Sound:** a short metallic thump, then the Ding and 2 or 3 tonefields of the scale ring softly and fade. The ring
  uses the handpan voices, so it fits every scale and root.
- **Strength:** the size of the accelerometer peak sets the level.
- **Detection:** the change of the accelerometer from rest goes above 1.5 g, and no touch on a pad or "A" started
  in the 20 ms before. Rest is a slow filter (0.5 s), so tilting the Orba while playing is no knock. The bump plays
  on the sample after the crossing; the larger of the two sets the strength (the peak comes 2–4 ms after the
  crossing).
- The touch guard tells knocks from pad strikes: in M4, every pad strike shook the body (0.8–1.9 g) 0–7 ms after
  its touch started. Knocks without a touch peaked at 1.5–3.9 g, handling at 1.4 g at most. PRD 0002 M7 measured
  firmer knocks (2.1–5.6 g) and pad strikes up to 2.1 g.
- The firmware finds the peak itself. The tap detector of the LSM6DSL found fewer than half of the knocks. At 416 Hz,
  the IMU gives a sample every 2.4 ms. A higher rate gives a shorter delay.
- The motor shakes the body by 0.16 g only, far below a knock. So the bump also works while the motor runs.
- At least 80 ms between two bumps, so the body does not trigger again while it shakes after the knock. A knock stays
  above 0.4 g for 38–52 ms.
- The bump works in play mode only. It does not change the bass root.
- [PRD 0010](0010-tak-from-below.md) splits the knocks by direction: a knock along Z (from below) plays a short, dry
  tak; every other knock plays the shell ring above. The detection does not change.

## The Ding and setup mode

1. Touch "A": the Ding starts at once. The firmware does not wait to see whether "A" is a hold.
2. While "A" is held, a touch on a pad or a volume button chokes the Ding (a fast fade, no click) and opens setup
   mode. **Since [PRD 0013](0013-chord-with-a.md):** a pad opens setup mode only after "A" is damped (point 3) or when
   the touch on "A" closed a setting; before that, "A" and the pad play as a chord.
3. Without a second input, the Ding is like any other note: lift and it rings, stay for 400 ms and it damps.
4. Setup mode lasts while "A" is held. In setup mode the pads play no notes.
5. **Settings (Frederik after M6 runs 8 and 9; the pads of [PRD 0009](0009-pad-layout-without-play.md)):** "A" + tap
   on pad 5 (scale), 6 (root) or 7 (tempo) opens that setting and changes nothing yet. A tap on "A" (no Ding) or 4 s without a touch closes it. While a
   setting is open, the pads play no notes.
   - **Scale menu (pad 5):** a tap on pad k picks scale k (pad 1 Kurd … pad 8 chromatic, PRD 0023), with or without "A". The
     menu stays open, so you can pick another one. No dial.
   - **Root (pad 6) and tempo (pad 7):** keep holding "A" and tap the same pad again (pad 6: root +1 octave, from
     the top octave back to the lowest, [PRD 0014](0014-third-root-octave.md); pad 7: tap tempo, the opening tap counts as tap 1), or release "A" and turn one finger anywhere
     on the ring to dial the value; a tap on the ring does nothing. While the tempo is open, the click plays as a
     preview, also with the band off. Turning from pad 6 or 7 with "A" held also dials it.
   - **Drum menu (pad 1) and bass menu (pad 2), like the scale menu** (Frederik, after M6; built in M7): a tap on
     pad k picks pattern k and turns the drums (the bass) on. A tap on the pattern that is already lit turns them
     off. The menu stays open until a tap on "A" or 4 s without a touch. No dial. The tap that opens the menu turns
     the drums (the bass) off, or on with the last pattern ([PRD 0006](0006-menu-entry-toggles.md)).
   - **Ambience menu (pad 3), the same** (Frederik, after M7; built in M8): a tap on pad k fades ambience k in, a
     tap on the lit one fades it out ([Ambience](#ambience-8-natural-sounds)). The tap that opens the menu fades the
     ambience out, or the last one in (PRD 0006).
   - **Sound menu (pad 4)** ([PRD 0007](0007-handpan-sounds.md)): a tap on pad k picks sound k (handpan, singing
     bowl, bell, kalimba, marimba, steel pan, santur, acoustic guitar) and strikes a soft Ding in it. Opening changes
     nothing; no dial. The notes and the bass use the sound; a ringing note keeps its own.

## Setup mode ("A" held)

| Pad | Tap | Dial (open the setting with "A" + tap, release "A", turn anywhere on the ring) |
| --- | --- | --- |
| 1 DRUM | open the drum menu and turn the drums off, or on with the last pattern (PRD 0006): then a tap on pad k picks pattern k (sparse to dense) and turns the drums on; a tap on the lit pattern turns them off (M7) | none (Frederik, M6) |
| 2 BASS | open the bass menu and turn the bass off, or on with the last pattern (PRD 0006): then a tap on pad k picks bass pattern k (simple to complex) and turns the bass on; a tap on the lit pattern turns it off (M7) | none (Frederik, M6) |
| 3 CHORD | open the ambience menu and fade the ambience out, or the last one in (PRD 0006): then a tap on pad k fades ambience k in; a tap on the lit one fades it out (M8; pad 3 since PRD 0009) | none |
| 4 LEAD | open the sound menu: then a tap on pad k picks sound k and strikes a soft Ding in it (PRD 0007) | none |
| 5 PLAY | open the scale menu: then a tap on pad k picks scale k (pad 5 since PRD 0009) | none (Frederik, M6) |
| 6 REC | open the root; again: root +1 octave (wraps, PRD 0014) (pad 6 since PRD 0009) | root, chromatic, D2 to D5 (−12 to +24 semitones, PRD 0014) |
| 7 BPM | open the tempo; tap tempo (3 taps, the first one opens) | tempo: 1 BPM a step, 5 BPM a step when you turn fast |
| 8 OCT | open the room sound and turn it on; again with "A" held: off, again: on (Frederik, M9) | room mix, from dry to an ambient wash, 4 % a step; it also turns the room on |

| Buttons | Action |
| --- | --- |
| "A" + Vol+ | vibration one level up: off → low → medium → high |
| "A" + Vol− | vibration one level down: high → medium → low → off |

**No play button, no panic stop** ([PRD 0009](0009-pad-layout-without-play.md)): the band plays while the drums or
the bass are on. "A" + pad 1 and "A" + pad 2 turn it off.

## Lights

The Orba has one RGB LED under each pad (8 in all).

**Play mode:**

- All 8 pads glow in one color: warm white (Frederik, M2–M5). The glow pulses very lightly with the tempo. The clock always
  counts, so you see the tempo also before the band starts. This light also shows that the Orba is on.
- A pad you play lights purple and fades back to the glow with the note. A harder strike gives a brighter purple
  (Frederik, M2–M5). A damped note fades faster.
- The lights must not delay a note. Each changed LED channel blocks the main loop for about 0.3 ms (100 kHz I2C),
  so a full update of all 24 channels would take about 7 ms. The firmware sends at most 2 channels per loop pass
  (`leds_flush_max`), and the CapSense edge is caught by an interrupt, so no frame is lost (M5, run 7: touch-to-sound
  4.9 ms at most).

**Setup mode:** while "A" is held, the LEDs show the state (M5; Frederik: works well): pad 1 green = drums on (dim red = off),
pad 2 the same for the bass; both pulse with the clock while on (PRD 0009). Pad 3 dim white (the ambience), pad 4
dim amber (the sound, PRD 0007), pad 5 the color of the scale, pad 6 bright when the root is not D, pad 7 pulses with the clock, pad 8 blue to
purple by the room mix (dim red = off, M9). After a change, the
LEDs show the value for 1.5 s:

| What | Lights |
| --- | --- |
| Drum menu (pad 1), bass menu (pad 2) | like the scale menu: all 8 pads dim, the current pattern bright; drums (bass) off: all dim (M7, proposal) |
| Scale menu (pad 5) | each pad dim in the color of its scale, the current scale bright (M6) |
| Ambience menu (pad 3) | like the drum menu: all 8 pads dim, the sound that plays bright; off: all dim (M8). The drones on pads 1–4 violet, the natural sounds on pads 5–8 green ([PRD 0008](0008-drones.md)) |
| Tempo (pad 7) | a gauge from 40 to 240 BPM (25 BPM an LED, clockwise from pad 1) that blinks with the clock; its tip flashes on each dial step, so 1 BPM shows too (Frederik, M6) |
| Room mix (pad 8) | a blue to purple ring gauge, 0 % (dry) to 100 % (full wash), one LED per 12.5 %; at 0 % one dim blue LED; room off: the gauge dim (M9) |
| Vibration (A + Vol) | the ring pulses green, brighter for a higher level; flashes red twice at off |
| Volume (Vol+ / Vol− without "A") | a ring gauge for 1.5 s, one LED per 12.5 %, the last one partly lit; at 0 one dim red LED (Frederik, after M5) |

## The dial

The dial changes a value without a jump:

1. Find the touch centroid on the ring and its angle around "A": θ = atan2(y, x). Only the 16 outer sensors count:
   the inner ones also see "A", which is held while you dial. On the recorded slide (PRD 0002) both gave the same
   clean angle; on a synthetic finger the error is 5° at most.
2. Follow the change Δθ = θ now − θ before (wrapped to ±180°), from the second frame of the touch on: the first frame
   lands the finger and can be far off (63° on the recorded slide).
3. Ignore a change below 15° (a dead band against noise at the seams between the pads).
4. Steps work like a detent: a step counts when the finger passes the next mark, and going back needs a full step,
   so jitter at a mark does not flip the value.

Each pad has 3 sensors: one inner sensor in the middle and two outer sensors toward the next pads (hardware.md,
Pads). So the ring has 24 sensors, about one every 15°, in the order of the labels, clockwise.

### Tap or dial

A touch can be a tap or a dial. The firmware tells them apart by the lift, not by the time:

- **Dial:** the finger stays on the ring and moves 15° or more. A dial works at any speed, also slowly for fine
  tuning.
- **Tap:** the finger lifts before it moves 15°. The tap acts on the lift. Between two taps the finger always lifts,
  even for a short time, and the CapSense sees that gap.
- **Tap tempo:** the firmware stores the time of each touch, and decides on the lift whether it was a tap. The tempo
  comes from the touch times, so it stays exact.

### Tempo dial speed

The tempo goes from 40 to 240 BPM. At 1 BPM a step, a big change takes many turns, so the speed of the finger sets
the step:

- **Slow:** 80 ms or more from pad to pad: 1 BPM a step, for fine tuning.
- **Fast:** less than 80 ms from pad to pad: 5 BPM a step, for big jumps.
- The speed is measured over one pad (45°, the last three steps): inside a pad the angle runs unevenly, because the
  outer sensors are 15° and 30° apart, so one 15° step alone gave false fast steps. The first two steps of a turn are
  slow.

The other dials need no speed rule.

### Dial steps

Clockwise is more, on every dial.

| Dial | One step | One turn |
| --- | --- | --- |
| Root (pad 6) | one pad (45°) = one semitone | 8 semitones; D2 to D5 is 4.5 turns (PRD 0014) |
| Room mix (pad 8) | 15° = 4 % | 96 %: 0–100 % in about one turn |
| Tempo (pad 7) | 15° = 1 BPM, 5 BPM when fast | 24 BPM slow, 120 BPM fast |

## Band start

The Orba starts quiet: the handpan plays alone. Nothing starts by itself, and the firmware never guesses a tempo
from your notes. A free start, ornaments or one long note would give a wrong tempo.

- **The clock always counts.** It counts bars silently at the set tempo, so the lights pulse with the tempo also
  without the band.
- **Start** ([PRD 0009](0009-pad-layout-without-play.md)): the band plays while the drums or the bass are on. A tap
  that turns one of them on while both are off starts the band at once: its lift is beat 1, the clock restarts
  there. The other one joins the running bar. Use tap tempo (pad 7) to start in time with your playing.
- **Stop:** when the last of them turns off, the band is silent. The clock keeps counting silently.
- **Tempo:** the last tempo, or the one you set with pad 7 (tap tempo or dial).
- **The band follows how loud you play** (Frederik, test 14). Not note by note: each played note moves a rolling
  average of the strengths by 20 % (about the last 5 notes). Soft playing (0.15 and below) sets the band to −8 dB,
  hard playing (0.75 and above) to full level, linear in dB between. The band level glides to it by 12 % a
  sixteenth (about 1.5 s at 90 BPM). The drums and the bass follow by the same amount; when you stop playing, the
  band keeps its level. Checked by `render_drums`: one soft note moves it by less than 1 dB, steady soft playing
  brings it to −8 dB, hard playing back to full.

## Drums: 8 patterns

- 8 simple, acoustic patterns, from sparse to dense. The drum menu (pad 1) picks one: pad k is pattern k. Sparse patterns are quiet clave and cajon taps. Dense patterns build syncopated hand percussion.
- **Sound:** acoustic hand percussion that fits the handpan: a cajon, a hand drum, a shaker and a clave. No kick,
  snare or hi-hat.
- A pattern is a few bytes of step data, as in `firmware/handpan/drums.c` today. The voices are synthesized
  ([ADR 0004](../adrs/0004-synthesized-drums.md)):

  | Voice | Sound |
  | --- | --- |
  | cajon bass | the low, round hit in the middle of the cajon front |
  | cajon slap | the sharp hit near the top edge of the cajon |
  | hand drum | an open tone of a frame drum, between the cajon bass and the slap |
  | shaker | a short burst of filtered noise |
  | clave | a short, high wood click |

  Built in M7: `drums.c` has these five voices and keeps the wood click (pattern 0) for the metronome and the tempo
  preview. The kick, the snare and the hi-hat are gone.
- Proposals, set by ear in M7:

  | Pattern | Drums |
  | --- | --- |
  | 1 | a soft clave on beat 1 |
  | 2 | the cajon bass on 1, a soft clave on 3 |
  | 3 | the cajon bass on 1, the cajon slap on 3 |
  | 4 | the cajon bass on 1 and 3, the slap on 2 and 4 |
  | 5 | pattern 4, plus a soft shaker in eighths |
  | 6 | pattern 4, plus the shaker in sixteenths and a hand drum tone on the "and" of 4 |
  | 7 | the cajon bass in a tresillo (3-3-2), the slap on 2 and 4, the shaker in eighths |
  | 8 | syncopated: the cajon bass in a tresillo, hand drum tones off the beat, the shaker in sixteenths, clave accents |

## Bass: it follows what you play

- The bass watches the notes you play and builds a bass line on their root.
- A note changes the bass root only if you play it on beat 1 or 3 (within a sixteenth on either side, about
  ±167 ms at 90 BPM). Ornaments and offbeat notes do not make the bass jump. How long you hold a note does not
  count: a hold damps the note.
- **Sound: a low handpan** (Frederik after test 12: the bowed bass was in your face). The voice of the handpan
  notes, an octave below the Ding, struck and then fading, so it breathes by itself and sounds like one instrument.
  The small speaker cannot play D2 (73 Hz) itself; the octave and the fifth above it carry the pitch, so the bass is
  struck towards the edge (more octave and fifth). An accent on beat 1 of each bar; each strike within 8 % in
  strength. A root change applies from the next bass note (a struck note keeps its pitch). Quieter than the notes
  (proposal, set by ear).
- **It rings like the handpan of the notes** (Frederik, test 13: damped and struck towards the edge, it did not
  sound like the same handpan on the Orba). No damping: a struck note rings out, and the rests are the steps without
  a strike. Struck like a normal tap (position 0.2). One voice per pitch, like a tonefield: a repeated root strikes
  its own voice again; a new pitch takes the voice struck longest ago. The speaker still drops the fundamental of
  D2..C#3; if the bass still sounds different, the next step is the Ding's octave (D3..C#4).
- With a hand drum picked, the bass plays low roots and high notes and walks the scale by itself
  ([PRD 0021](0021-bass-with-a-hand-drum.md)).
- The bass menu (pad 2) picks 1 of 8 bass patterns, from simple to complex: pad k is pattern k. A pattern is two
  bars long and sets the rhythm and the steps (root, fifth, octave, tones of the scale). Every pattern has steps
  without a strike, so the bass breathes (Frederik after the first M7 render: it needs rests).
  The bass rule above sets the root. Proposals, set by ear in M7 (bar 1 | bar 2):

  | Pattern | Bass |
  | --- | --- |
  | 1 | the root on 1 of each bar |
  | 2 | the root on 1 and 3 \| the root on 1 |
  | 3 | the root on 1, the fifth on 3 \| the root on 1, a fifth on 4 leads back |
  | 4 | the root on 1, the fifth on 3, the octave on 4 \| the root on 1, the fifth on 3 |
  | 5 | the root on 1 and on the "and" of 2, the fifth on 3 \| the root on 1, the fifth on the "and" of 2 |
  | 6 | the root in a tresillo (3-3-2) \| the same, the last note a fifth |
  | 7 | a line of root, fifth and octave with gaps, in eighths and sixteenths |
  | 8 | a line with passing tones of the scale, with gaps |

- No octave control. The bass stays in one fixed range below the Ding (about D2 for the root D). A root shift folds
  it back into that range. If the speaker cannot play it (speaker test, PRD 0001, M4), we move the range up once in
  the firmware.

## Ambience: 8 natural sounds

A quiet natural background under the handpan, with or without the band (Frederik, after M7; it replaced the
looper).

[PRD 0008](0008-drones.md) changed the menu: pads 1–4 are 4 drones on the root and its fifth (tanpura, shruti box,
soft pad, overtone drone), pads 5–8 the 4 natural sounds kept: water drops, waterfall, fireside, night. Rain, ocean,
wind and forest are gone. One sound plays at a time. The table below is the M8 state.

- **Controls:** "A" + tap on pad 3 (CHORD, since PRD 0009) opens the ambience menu and fades the ambience out, or the last one in
  ([PRD 0006](0006-menu-entry-toggles.md)). A tap on pad k fades ambience k in (about 3 s); a
  tap on the lit one fades it out. A tap on another one crossfades. The menu stays open until a tap on "A" or 4 s
  without a touch, like the drum and bass menus. At power-on it is off, with its last pick (PRD 0009).
- **Level:** fixed and quiet, an add-on below the handpan and the band (Frederik, test 16: it was too loud; now
  9 dB lower, rms about 0.014). A level dial can come later.
- **Synthesized, not recorded.** Recordings do not fit: the code has 48 KB of flash and `play` already uses about
  20 KB, while 10 s of one sound at 16 kHz and 8 bit is 160 KB. The W25Q40 (512 KB) is never written, and the upper
  448 KB of internal flash is outside the chip's specification. Recordings would also need a license
  ([ADR 0004](../adrs/0004-synthesized-drums.md)). Natural ambiences are mostly shaped noise and small random
  events: noise through slowly moving filters, drops, bubbles, crackles, chirps. They use the parts of `modal.c`
  (noise, filters, resonators). Because the sound is generated, it never repeats.
- **The 8 sounds** (proposals, set by ear in M8):

  | Pad | Ambience | How | Expected |
  | --- | --- | --- | --- |
  | 1 | Rain | high noise, random soft drop clicks | very convincing |
  | 2 | Water drops | a drop every 1.5–5 s (now and then two close together): a tiny noise click and a pure sine that rises an octave in about 12 ms while it fades; no echo | replaced the brook (not recognizable) and the cave drips (artificial, the echo too much) |
  | 3 | Waterfall | dense deep noise with a slow surge | very convincing |
  | 4 | Ocean | deep noise in waves of 8–12 s that swell and break | very convincing |
  | 5 | Wind | noise through a slowly moving band filter, gusts | very convincing |
  | 6 | Fireside | a low warm rumble, random crackles and pops | good |
  | 7 | Night | crickets (short high chirp trains) over a soft wind | good |
  | 8 | Forest | wind in the leaves, now and then a bird | moderate: synthesized birds can sound artificial |

- **Load:** test 16 measured 31.5 % for the audio interrupt with the band and an ambience, over the 25 % limit.
  The ambience now renders one loop per sound, its small helpers inline, without a division per sample, and idle
  drop resonators skip; on the Mac that is about 40 % less time, with the same sound (1 LSB). Test 17 measures it on
  the Orba.
- **Render first:** each ambience renders on the Mac as a WAV, and Frederik listens before it goes onto the Orba
  (F11). The host check (F12) covers the fades: in, out, crossfade, no click, and that a sound changes over time.

## Room sound

Pad 8 turns a reverb and a delay on and off. The pad 8 dial sets one mix: the reverb decay time and the delay
wet / dry balance change together.

Built in M9 (`firmware/handpan/room.c`; Frederik on the Mac and the Orba: "very nice"):

- **What goes into the room:** the handpan notes and the bump. The drums, the bass and the ambience stay dry: the low
  bass would get muddy, and the ambience is already a space. Since [PRD 0021](0021-bass-with-a-hand-drum.md) the bass
  goes into the room too (Frederik: the echo is gone, and the bass is the same handpan).
- **Reverb:** mono, Freeverb style: 8 damped comb filters and 4 allpasses (Freeverb's lengths, scaled to 48 kHz).
  The speaker is mono; the headphones get the same signal on both sides.
- **Echo (went with PRD 0018: flash for the hand drums; the reverb is up to 1.3 times louder at full
  mix instead):** on the dotted eighth of the tempo (0.5 s at 90 BPM), halved while longer than 0.74 s (50 BPM: 0.45 s).
  The echoes also go into the reverb. A small tempo change glides the echo time; a large one fades the echo out
  and back in (5 ms).
- **The mix (0–100 %):** the reverb decay grows from about 2 s to about 6 s (to −60 dB); the reverb level and the
  echo level grow faster at the low end (mix × (2 − mix)), so 36 % is clearly a room; the echo feedback grows from
  0.15 to 0.55. At 0 % the output is the dry sound, bit for bit.
- **On and off:** the send fades in or out in 20 ms; when off, the tails ring out. 20 s after off (the tails are
  below −80 dB) the room stops computing.
- **At the start:** on, at 36 % (Frederik, M9; saved from M10).
- **Level (Mac render, a handpan phrase):** 36 %: +0.7 dB of energy, the same peak; 100 %: +3.3 dB, the peak 1.4
  times the dry peak. The limiter catches the rest.
- **RAM:** the reverb 55 KB of float in SRAM1 (`.sram`), the echo 36 KB (16 bit, half rate, 0.75 s) in DTCM. The test
  log region of the probe images stays free.
- **Load:** 8.7 % of a block at most (test 20; the estimate from the code was 5 %: the delay lines are in SRAM1).
- **Render first:** `tools/render_room.c` writes `build/host/room/dry.wav`, `default.wav` (36 %) and `full.wav`
  (100 %) and checks the decay, the echo time, the level, no runaway, the dry path and the stop when off.

## Vibration

- Each note you play gives a short motor pulse.
- Lower and stronger notes pulse harder: a hard Ding pulses most, a soft high tonefield least.
- The vibration level ("A" + Vol+ / Vol−) sets the top strength: low 30 %, medium 65 %, high 100 % PWM duty. At off,
  there are no pulses. The weakest pulse is 20 %, where the motor is first felt (PRD 0002, M7).
- A pulse lasts 30 ms for the softest strike and up to 50 ms for the hardest (M10). 30 ms is the shortest pulse
  Frederik felt; the stock firmware uses 50 ms.
- The strength (M10): duty = 20 % + (top − 20 %) × strength × (1 − 0.02 × semitones above the Ding). A hard Ding gets
  the top of the level, the highest tonefield about half of it, a very soft note about 20 %. Only played notes
  pulse: not the soft Ding of the root dial, not the bump. "A" + Vol+ / Vol− gives one 60 ms pulse at the top of the
  new level.
- The bump works while the motor runs ([Bump](#bump-a-knock-on-the-body)).
- **Off at the first start.** A new firmware, or settings that cannot be read, start with vibration off. "A" + Vol+
  turns it on; from then on the saved level comes back after power-on (Frederik: he often plays in a quiet
  room).

## Settings after power-on

5 s after the last change, the firmware saves:

- the scale and the root
- the tempo (BPM)
- the room sound on / off and the room mix (the first start: on, 36 %)
- the vibration level
- the drums on / off and the drum pattern
- the bass on / off and the bass pattern
- the ambience on / off and which one (the pad since [PRD 0008](0008-drones.md), saved layout version 2; a version 1
  save maps the old ambience to the nearest kept sound)
- the volume; at power-on it comes back at 60 % at most, so a loud evening does not blast at the next start
  (Frederik, M10)

At power-on it loads them. No setup needed. The band stays stopped until you start it, also when the drums or the
bass are on. A saved ambience fades in at power-on.

Built in M10: `struct controls_saved` in `controls.h` (16 bytes, with a layout version, so a later firmware can
still read it; PRD 0007 keeps the sound in its spare byte), `controls_save` and `controls_restore` (every value clamped to its range), `settings.c` in flash sector
3 ([ADR 0006](../adrs/0006-settings-in-flash-sector-3.md)). The image saves 5 s after the last change and at the end
of the run (also at the low-battery power-off). A save that must erase the full sector (one in 256) waits for the
end of the run: the erase stops flash reads for about 0.2 s, and the sound would buzz. Restoring stock overwrites
sector 3, so the first start after stock uses the defaults and its first save waits for the end of the run.

## Where this PRD differs from the spec

| Spec says | This PRD | Why |
| --- | --- | --- |
| Button A, a tactile button | "A" is the CapSense center sensor (touched above 75, released below 66) | measured, [hardware.md](../../hardware/hardware.md#pads-capsense-measured-on-the-orba) |
| 8-LED outer ring | one RGB LED under each pad | measured, hardware.md (LED driver) |
| NVS | internal flash sector 3 (0x0800C000), small records appended, erased only while no sound plays | NVS is an ESP32 store; our firmware runs on the STM32 only ([ADR 0001](../adrs/0001-own-firmware-on-the-stm32-only.md)). An erase stops the CPU, and so the audio, for hundreds of ms |
| Pad 6: a 2-bar looper with decay α ("Frippertronics"), MIDI events | pad 6 opens the ambience menu: 8 synthesized natural sounds; no looper | Frederik, after M7: no looper; an ambience fits the meditative instrument better |
| sample or synth voice | synthesized voices, also for the ambience | 48 KB of flash for the code leaves no room for samples ([ADR 0004](../adrs/0004-synthesized-drums.md)) |
| tilt sets a master low-pass filter, 300 Hz to 12 kHz | not in this PRD | moved to [experiment PRD 0005](../experiment-prds/0005-tilt-and-roll-gestures.md) with the other tilt and roll ideas (Frederik) |
| Pad 5 starts and stops the master clock | pad 5 starts and stops the band; the clock always counts bars silently | Frederik: the band never starts by itself |
| Drums: Euclidean E(k, 16), the pad 1 dial sets k | 8 fixed patterns, sparse to dense; the drum menu picks one (a tap on pad k) | Frederik: simple acoustic patterns, one per pad; after M6: menus, not dials |
| Pad 2 dial: bass complexity and octave shift | complexity only: the bass menu picks 1 of 8 bass patterns; the bass stays in a fixed range | Frederik; after M6: a menu, not a dial |
| 0 ms trigger latency | no wait for a hold; the real time is one CapSense frame (2.2 ms on average, 3.9 ms at most) plus one or two audio blocks (1.33 ms each) plus the DAC | a note cannot start faster than the next audio block (PRD 0002, M6) |

## Scope

### In scope

Everything above.

### Out of scope

- Bluetooth, USB MIDI, the ESP32.
- More than 8 scales.
- A looper (Frederik, after M7: replaced by the ambience).
- Recorded ambience samples: they do not fit the flash ([Ambience](#ambience-8-natural-sounds)).
- Tilt and roll gestures, including the tilt filter of the spec: [experiment PRD 0005](../experiment-prds/0005-tilt-and-roll-gestures.md).
- Drum and bass variations (fills, changes from bar to bar): [PRD 0005](0005-band-variations.md) (Frederik, M7: the drums are fine for now).
- A second bump sound for a knock from below: [PRD 0010](0010-tak-from-below.md) (a tak; the "Gu" boom of
  [experiment PRD 0003](../experiment-prds/0003-gu-boom-from-below.md) was dropped).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Play mode: the 9 notes as in [Play mode](#play-mode-a-not-held). All 9 can ring at the same time. |
| F2 | A touch starts its note in the first audio block after the CapSense frame that shows it, at most 10 ms after the chip's report (measured worst case about 6.6 ms plus the DAC). The status block shows the touch-to-sound time. |
| F3 | "A": the Ding starts at once; a pad or a volume button while "A" is held chokes it without a click and opens setup mode (a pad only after "A" is damped, [PRD 0013](0013-chord-with-a.md)). |
| F4 | Setup mode: every tap, dial and button as in [Setup mode](#setup-mode-a-held) (no panic stop since PRD 0009). |
| F5 | The dial as in [The dial](#the-dial). |
| F6 | The lights as in [Lights](#lights). |
| F7 | The drum patterns, the following bass, the ambience and the room sound as described above. |
| F8 | Vibration as in [Vibration](#vibration), in 4 levels (off, low, medium, high), from PRD 0002, L7. |
| F9 | Settings saved 5 s after the last change and loaded at power-on, in flash sector 3 only. Never the W25Q40, never the option bytes. |
| F10 | All notes, drums, bass, the ambience, reverb and delay together do not clip, and the audio interrupt stays inside its block: the slowest block at most 40 % ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md), proposed; PRD 0002 L5 set 25 %). |
| F11 | Every voice renders on the Mac first (like `tools/render_drums.c`), and Frederik listens before it goes onto the Orba. |
| F12 | The portable logic (touch features, dial, bass rule, ambience fades, bump detection) has a host check that fails when the logic breaks. |
| F13 | The battery rules of PRD 0002 apply: the firmware runs `power_task` about once a second. It charges on USB with the stock rule ([ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md)) and turns the Orba off below 3.695 V. |
| F14 | Strength, hold and position shape each note as in [Touch and sound](#touch-and-sound). A soft and a hard strike, a quick lift and a finger that stays, the middle and the edge of a pad sound clearly different. |
| F15 | The bump as in [Bump](#bump-a-knock-on-the-body). A pad strike or the motor never plays a bump. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | Handpan voice on the Mac: the 9 notes of D Kurd 9 as WAVs, each at 3 strengths and 3 positions, plus a damped note, the bump and a run through all 8 scales, with a level check | Frederik likes the sound and the scales |
| M2 | Play mode on the Orba with strength and `power_task` (F1, F2, F13, F14), fixed scale and root, a limiter on the mix (9 hard notes in one block peak at 8 times one note, M1) | Frederik plays; the status block shows the touch-to-sound time and the strength of each touch |
| M3 | Damping by hold and position on the Orba (F14) | Frederik hears the damping and the bright edge |
| M4 | The bump (F15) | 20 knocks play 20 bumps; 50 pad strikes and a running motor play none |
| M5 | The Ding choke and setup mode taps: scale, root, band start, tap tempo, panic stop, the lights (F3, F4, F6) | by hand on the Orba |
| M6 | The dial (F5) on pads 3, 4 and 7 | the value follows the finger without jumps |
| M7 | The drum voices on the Mac, then the drum patterns, the drum and bass menus, and the following bass on the Orba | Frederik likes the drum WAVs; the host check passes; Frederik plays along |
| M8 | The ambience: the 8 sounds on the Mac, then the ambience menu on the Orba | Frederik likes the ambience WAVs; the host check passes; the ambience fades in and out under the handpan on the Orba |
| M9 | Reverb and delay (F10) | no clipping, the audio interrupt inside its limit |
| M10 | Vibration levels and settings after power-on (F8, F9) | the settings survive a power cycle |
| M11 | Frederik checks it | by hand |

## Continue here

M1 to M10 done. M10 closed after test 21: the settings survive a power cycle, and Frederik finds the
note pulses "very nice".

M11 done: Frederik checked the requirements during tests 1–21 and closed the PRD without the extra
test 22 ("I'm happy and we can always iterate"). PRD 0003 is done. Next:
[PRD 0004](0004-daily-use-power-and-lifecycle.md), daily use: power and lifecycle. Also for his review: [ADR 0006](../adrs/0006-settings-in-flash-sector-3.md) and
[ADR 0007](../adrs/0007-audio-load-budget-40-percent.md) are still "proposed". Open items are in
[Open for later milestones](#open-for-later-milestones).

This section is the starting point for the next session.

### M10 (done)

- Vibration per note: lower and harder notes pulse stronger and longer, inside the level ("A" + Vol+ / Vol−).
- The settings: saved 5 s after the last change and at the end of the run, loaded at power-on; the volume comes back
  at 60 % at most (Frederik). `debug[29]` saves, `[30]` failed saves, `[31]` 1 = settings loaded at power-on.
- Held Vol+ or Vol− repeats (after 400 ms, every 100 ms); both held still end the test run.
- Checked on the Mac (`tools/test_controls.c`): the repeat, a save and restore of every setting, the volume cap, an
  unknown layout version, values out of range.
- Test 21 on the Orba: the settings came back after a power cycle, the saves worked, the load with everything
  playing (an ambience too) was 33.6 %; Frederik: the note pulses feel "very nice".

### M9 (done)

- The load: the firmware builds with `-O2 -ffp-contract=fast` instead of `-Os`. With `-Os` GCC called `pulse_tick`
  and `m_noise_from` once per sample, so the voice state of the handpan, the bass and the drums lived on the
  stack; now it stays in registers, and `a * b + c` is one instruction. The play image: 35.0 KB of 48 KB. Test 20:
  20.0 % with the room (was 32.8 % without it).
- The budget: 40 % for the slowest block, proposed in [ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)
  (tests 17–19 at 30–36 % showed no slower touches and no lost frames).
- The room sound: `room.c` ([Room sound](#room-sound)), on pad 8 in setup mode, the dial on pad 8, the lights;
  `audio.c` renders the handpan into its own buffer and the room adds it to the mix. The status block now has 5
  parts: `debug[19..23]` the slowest block (drums and bass, ambience, handpan, room, limiter), `debug[24..28]` the
  slowest of each.
- Fixed: two fingers of a chord moved the dial angle, so play mode showed the setup lights (pad 1 green) during
  chords (test 19, Frederik). A turn counts as a dial only when setup is open or a setting is open.
- Decided by Frederik (after test 20): the pad 8 tap (the tap that opens the room turns it on; more
  taps toggle), the start value (on, 36 %), only the handpan in the room. ADR 0007 is still "proposed".

**M9 so far:** test 18 measured the load per part (the band was the expensive part). Changed, without
an audible difference: a drum voice computes its strike noise and its direct noise only while they sound (a few
ms, not the whole tail); every voice, mode and partial ends at its own −60 dB instead of −80 dB (the ambience
alone sits about 30 dB down). On the Mac the band (drums 8 + bass 8) went from 58 to 34 ns a sample; the handpan
WAVs differ by at most 12 LSB, the drums over 200 bars by 0.1–0.3 dB of energy. A bug on the way: a fade woke a
silent voice with old state (fixed: a silent voice stays silent). Test 19 on the Orba: 32.8 % (band 13.0 %,
handpan 14.6 %).

**First step of M9 (done in test 18): measure the load per part.** Test 17 measured 29.7 % for the audio interrupt (budget 25 %, F10)
with the band, an ambience and many notes; test 15 without the ambience 20.9 %. Add cycle counters for each part of
`fill` in `audio.c` (drums and bass, ambience, handpan, limiter) to the status block, run a test with everything
playing, then optimize the part that costs most, or raise the budget on purpose (with Frederik), before the reverb
adds its share. The reverb RAM estimate: about 27 KB at 16 bit (Freeverb style), a 1 s delay about 94 KB at 16 bit.

### M8 (done)

- `firmware/handpan/ambience.c` with `tools/render_ambience.c`: the 8 sounds of [Ambience](#ambience-8-natural-sounds),
  each from noise, slowly moving filters and random events, balanced to a quiet background (rms about 0.04; the
  crickets of Night a bit lower). Fades of 3 s (squared, so they sound even), a crossfade over two slots, its own
  random state per sound. Checked: levels, the fade in starts quiet and without a click, the fade out ends in
  silence, no gap in a crossfade, the ocean comes in waves, the block size does not change the sound. 7–20 ns a
  sample on the Mac; the load on the Orba is measured in the device test.
- To listen to: `build/host/ambience/1_rain.wav` … `8_forest.wav` (25 s each, with the fade in). The sounds, their
  balance and the overall level are proposals.
- The zig-zag note layout (Frederik, via a side session): `handpan_tune` places scale note r on pad
  `pad_of_note[r]` = 4, 5, 3, 6, 2, 7, 1, 8; the scale check of `render_handpan` compares by pad. Not yet on the
  Orba.
- After the first render (Frederik): the rest sounds great; the forest had too much hiss (its rustle is now 600 Hz
  to 2.5 kHz and comes in gusts, often almost silent, so the birds come through); the brook was not recognizable
  and became cave drips (pad 2). Frederik: the cave drips sounded artificial and the echo ridiculous; they became
  plain water drops, less often, a pure rising sine with a small click, without echo (the 14 KB of the echo are free
  again).
- Frederik: the 8 sounds are good (after the forest and pad 2 changes).
- The ambience menu on pad 6 (`controls.c`: menu 5, `DO_AMBIENCE`; `play.c`: start, crossfade, stop; `audio.c`: the
  ambience in the mix; green menu lights). The panic stop leaves it playing. Checked by `test_controls`. Next:
  test 16 on the Orba.

### State

- Branch `feat/prd-0003-handpan`. The image is `firmware/handpan/play.c` (`build/fw/play.bin`, image 30, about 17 KB of the
  48 KB). Each run ends in DFU (Vol+ and Vol− held 2 s without "A"); then `python3 tools/read_status.py`. Restore
  stock at the end of a session ([hardware.md, Development loop](../../hardware/hardware.md#development-loop)).
- The portable modules with host checks (commands in CLAUDE.md): `touch.c` (touch, strength, position, damping, seams),
  `controls.c` (play and setup mode, the settings, taps, tap tempo, the clock `ctl.bpm` / `ctl.beat_ms`),
  `dial.c`, `bump.c`, `handpan.c` (voice), `modal.c` (synth parts). `play.c` keeps the lights, the band placeholder
  and the log.
- Before you call a step done: `make -C firmware/handpan` and all host checks (`render_drums`, `render_handpan`,
  `test_touch`, `test_bump`, `test_controls`, `test_dial`) pass.
- Measured on the Orba (runs 1–11): touch-to-sound about 4 ms median, 4.9 ms at most; audio interrupt 16–20 % with
  the handpan, 22 % with the click band. The CapSense data-ready edge is read by an interrupt (EXTI 12). Charging on
  USB works (run 8).

### Built in M6

- `firmware/shared/dial.c` with `tools/test_dial.c` (the recorded slide in `tools/slide_data.h` and a synthetic finger);
  the dial cases in `tools/test_controls.c`; `drums_tempo` (a tempo change without a restart); `play.c` shows the
  dial and records `debug[15]` (largest jump) and `debug[16]` (dial steps).
- A gesture is all pad touches from the first setup touch to the last lift. Once it turned 15°, no lift is a tap,
  and new pad touches play no note, also after "A" is released. The dialed value belongs to the first pad.
- Confirmed by Frederik (run 11): the root dial plays a soft Ding at each new root; the root shows as a gauge (up
  from D clockwise in orange, down counterclockwise in blue, 1.5 semitones an LED, D = pad 1 white).
- After run 8 (Frederik: dialing while holding "A" is awkward; on pad 7 nothing seemed to happen): the settings
  navigation of [Setup mode](#setup-mode-a-held) item 5 ("A" + tap opens, then dial without "A"), the tempo click
  preview, and the tempo display on pads 1, 2, 6, 7. `dial.c` now clears "moved" on the lift.
- After run 9 (Frederik: much better): the scale became a menu (a tap on pad k picks scale k, no dial), and the
  tempo dial shows a blinking gauge with a flash per step.
- After run 10 (Frederik: the scale menu works): the tempo gauge is the only tempo display.
- Run 11: clean; Frederik closed M6.

### What M6 builds (the plan, kept for reference)

The dial on pads 3 (scale), 4 (root) and 7 (tempo), as in [The dial](#the-dial). Pads 1 and 2 (patterns) get their
dial in M7, pad 6 in M8, pad 8 in M9.

1. **A new portable `dial.c` with a host check** (F12). Per CapSense frame: the touch angle on the ring from the
   sensors, Δθ wrapped to ±180°, the 15° dead band, the steps of the table in [Dial steps](#dial-steps), and the
   tempo speed rule (pad to pad under 80 ms: 5 BPM a step).
2. **Sensor angles.** Logical pad p (label p + 1) is at p × 45°, clockwise. Its inner sensor (3g) is at the pad
   center, the outer sensor toward the next pad (3g + 1) at +15°, the one toward the previous pad (3g + 2) at −15°
   (hardware.md, Pads; the group-to-pad map is `capsense_pad`). The outer sensors lie 15° apart across a seam and
   30° apart inside a pad.
3. **"A" is always held while you dial.** The inner sensors see "A" up to 0.6 of the center signal. Use the inner
   sensor minus the center signal (as `touch.c` does), or the outer sensors only. Decide with the slide data below.
4. **Tap or dial in `controls.c`.** A tap acts on the lift only if the finger moved less than 15°. A sliding finger
   also touches the next pads: `touch.c` gives them strikes and lifts. Once a touch has moved 15° or more, no lift is
   a tap until all pads are released. Tap tempo keeps the touch times.
5. **The dialed value** belongs to the pad where the touch started. Root −12 to +24 semitones (PRD 0014), tempo 40–240 BPM, scale
   0–7 (a step per 45°, wraps or stops at the ends: decide; PRD says "all 8" in one turn).
6. **Lights while dialing** (proposals to confirm): scale: the LED under the finger in the scale color; root: a ring
   gauge, one color an octave, white on each D ([PRD 0014](0014-third-root-octave.md)); tempo: LEDs 1 and 5 pulse with the clock (PRD).
7. **Test on the Orba:** the value follows the finger without jumps, slow and fast; a tap still acts as before.

### Data for the dial

- The only slide recording is PRD 0002 M6 step 6 in `build/device/log_23.csv` (git-ignored, on Frederik's Mac):
  one slow slide from pad 1 to pad 8, signals divided by 4, one row every 10 ms. Copy a few frames into the host
  check. The sensor order of that slide: 11, 10, 14, 13, 15, 18, 19, 23, 22, 2, 1, 5, 4, 8, 7; on pads 3 and 4 the
  inner sensor led.
- `log_30.csv` is overwritten by each run of `play`. A new slide recording in M6 is cheap: log the frames while the
  dial is active.

### PRD change after M7: ambience instead of the looper

Frederik dropped the looper. Pad 6 now opens an ambience menu with 8 synthesized natural sounds
([Ambience](#ambience-8-natural-sounds)); M8 builds it. Test 12 (M7 on the Orba) comes first.

### Built in M7 (not yet checked by ear or on the Orba)

- Frederik after the first render: the drums are fine for now (variations in a later PRD); the bass sounded
  clinical and needed rests. Reworked the same day: two-bar patterns with rests (20–72 % of the time, checked by
  `render_drums`) and a living bow tone. Frederik: sounds good. The listening part of the M7 check is
  done. Test 12 on the Orba: the drums are fun to jam with; the bowed bass was in your face, so the bass became a
  low handpan (test 13). Frederik liked the low handpan WAVs; on the Orba it did not sound like the same handpan,
  so it now rings out (test 14).
- **What to listen to** (`build/host/band/`, after the `render_drums` command in CLAUDE.md): `click.wav`,
  `drums_1.wav` … `drums_8.wav`, `bass_1.wav` … `bass_8.wav` (root D2, Kurd), `band_1.wav` … `band_8.wav` (drum
  pattern k with bass pattern k), `band_follow.wav` (pattern 4 with bass 3; the root moves to A on bar 2 and to F on
  bar 3). All at 90 BPM, 4 bars. The voices, the patterns, the attack and the levels are proposals, set by ear.
- `drums.c`: the hand percussion (cajon bass, cajon slap, hand drum, shaker, clave; the wood click stays for the
  metronome), the 8 patterns of [Drums](#drums-8-patterns), `DRUMS_SILENT` (the clock runs for the bass alone),
  `drums_pattern` (no restart). It renders per voice and per resonator over the block, with its own noise per voice:
  the M2 load fix, and the sound is the same for any block size (checked: 64 against 37 samples, no difference).
  Levels: the drums at 0.6 of their old level, so drums and bass stay below 0.99 together.
- `bass.c`: first a bowed bass; after test 12 a low handpan (the voice of `handpan.c`, exported as
  `handpan_voice_*`, an octave below the Ding); after test 13 it rings out, struck like a tap, one voice per pitch.
  The 8 two-bar
  patterns with rests of [Bass](#bass-it-follows-what-you-play), the follow rule: a note on beat 1 or 3
  (±1 sixteenth) moves the root, folded into D2..C#3, from the next bass note on. A scale or root change resets the bass root to the Ding.
  The drum clock calls it, so both share beat 1.
- `controls.c`: the drum and bass menus ([Setup mode](#setup-mode-a-held) item 5); `DO_PATTERN` changes a pattern
  without a restart. `play.c`: the band, the follow rule on every played note, the menu lights (drums orange, bass
  blue; all dim, the playing pattern bright).
- The Ding: its own strength scale for "A" (75 soft, 170 hard: one sensor, it reads lower) and +3 dB (Frederik: the
  Ding should be louder, it is the root).
- Old images: `m5` and `probe_pads` play pattern 8 where they played the rock groove.
- Not yet measured: the audio interrupt with all drums, the bass and the handpan (it was 22 % with the old click
  band before the drum fix).

### Open for later milestones

- The test log `struct rec` and `debug[0..16]` of `play.c` are described at the top of `play.c`.

## Test session

Each image ends in DFU, then `python3 tools/read_status.py` prints the status block and saves the log. Flash with
`dfu-util -a 0 -s 0x08000000:leave -D build/fw/<image>.bin` (Vol+ held at power-on for DFU). Restore stock at the end
([hardware.md, Development loop](../../hardware/hardware.md#development-loop)).

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `play` (first) | M2, M3 | On USB. Play freely. Then on purpose: each of the 9 notes; soft and hard taps on pad 1; pad 1 in the middle, at its left edge and at its right edge; a finger left on pad 1 (the note damps after 400 ms); "A" alone, several times (pads 4 and 5 must stay silent); Vol+ and Vol−. Hold Vol+ and Vol− together for 2 s to end (into DFU), then read the status | `debug[1]` touch-to-sound max under 10 ms (F2), `debug[3]` loop pass, `isr_max_cycles` below 72,000 (25 %); `log_30.csv`: first frame against the peak (is one frame enough for the strength?), the outer sensors at the edges, no pad touch while "A" is touched. **Done** (50 s, 90 touches, speaker): touch-to-sound 1.9 ms median, 2.7 ms max (from the frame read); loop pass 1.8 ms; `isr_max_cycles` 71,595 (24.9 %) with the handpan alone; no pad touch from "A"; damping worked on pad 1 and "A". Frederik: soft / hard and damping fine, the edge not brighter. Log: first frame a median 65 % of the peak (28 % at worst); edge taps on pad 1 also played pad 8 or pad 2 (3 times) |
| 2 | `play` (second) | M2, M3 | As run 1, with more taps in the middle and at both edges of pads 1 and 5, and taps on the seam between pads 1 and 2 | `debug[1]` under 10 ms with the wait for frame 2; `isr_max_cycles` far below 71,595 (voice state in registers); the edge clearly brighter on the speaker; a seam plays one note (`seam` in `log_30.csv`). **Done** (151 s, 267 touches, speaker): touch-to-sound 4.1 ms median, 7.3 ms max (from the first frame, with the wait for frame 2); `isr_max_cycles` 46,573 (16.2 %); 8 seam touches dropped. Frederik: the edge clearly brighter, a finger on the seam plays one note. Found: a false touch on pad 6 at every start (a false first frame, then 50 ms without frames; it also gave the 51.7 ms in `debug[1]`). Fixed in `capsense_init` (drops 500 ms of frames), to check in the next run |
| 3 | `play` (M4, 2.5 g) | M4 | On USB. Power on: no note may sound at the start (the fix of run 2). Then 20 knocks on the side of the body, with the flat hand, about once a second, soft and hard. Then 50 pad strikes, soft and hard, without knocks (each note pulses the motor). Hold Vol+ and Vol− 2 s, read the status | `debug[7]` bumps: about 20 after the knocks and no more after the strikes; `debug[9]` the largest shake without a bump; `debug[10]` 0x6A; no record at the start in `log_30.csv` (pad 10 rows are the shakes). Replay of the PRD 0002 M7 log through `bump.c`: 15 of 16 knocks (the one at 2.1 g is missed), 0 of 26 pad strikes, 0 for the motor. **Done** (115 s, 159 touches, 68 shakes): no note at the start (the CapSense fix works); touch-to-sound 8.1 ms max; `isr_max_cycles` 52,768 (18.3 %); only 10 bumps for about 20 knocks: these knocks were softer. Shakes without a touch: 20 at 1.5–3.9 g (the knocks), 12 at 0.8–1.4 g (handling). Pad strikes: 36 shakes at 0.8–1.9 g, each 0–7 ms after its touch started. No shake from the motor |
| 4 | `play` (M4, 1.5 g) | M4 | As run 3: power on, 20 knocks (soft and hard), then 50 pad strikes. Also pick the Orba up and put it down a few times. Listen to soft against hard taps: the level curve is new (Frederik after run 3: "the difference is very little") | `debug[7]` about 20 bumps; `debug[8]` counts the pad strikes the touch guard dropped; no bump from pad strikes or handling; soft and hard clearly apart. **Done** (86 s, 131 touches, 58 shakes): 19 bumps from knocks at 1.52–3.34 g; 7 shakes without a touch stayed silent (0.97–1.50 g: handling, or a very soft knock); no bump from pad strikes (up to 2.0 g, 3 dropped by the touch guard); no note at the start; touch-to-sound 4.2 ms median, 6.0 ms at 95 %, 9.6 ms max (once, on "A"); `isr_max_cycles` 55,668 (19.3 %). Frederik: "the velocity mapping is great", the bumps feel good. Vibration off for the next tests (quiet room) |
| 5 | `play` (M5) | M5 | On USB, speaker. Play a few notes (the glow pulses lightly with the clock, 90 BPM). Then, holding "A" for each: tap pad 3 a few times (next scale: LEDs 1..N in the scale color; play to hear it), tap pad 4 (root back to D); tap pad 1 (drums on, pad 1 green), then pad 5 (the wood click starts at once), pad 5 again (it stops); tap pad 7 three times in a tempo (LEDs 1 and 5 pulse), then start the band again; double tap pad 5 (panic: all red twice, all stops); "A" + Vol+ (vibration on: a short pulse, the ring green), "A" + Vol− back to off (red twice). Touch "A" and let it ring; touch "A" then a pad (the Ding stops at once). Vol+ / Vol− alone change the volume | each step by hand, as described; no note from a pad while "A" is held; `log_30.csv` as before. **Done** (202 s, 243 touches): Frederik: works well (the bass is still missing, M7). No fault, no errors; `isr_max_cycles` 54,551 (18.9 %). Touch-to-sound 4.2 ms median, but 10.3–12.1 ms on 5 touches (run 4: 9.6 ms at most); the loop pass stayed at 1.6 ms, so likely a gap of about 9 ms between the first two CapSense frames (a missed data-ready edge, or a slower scan during touches). Frederik: add a volume display |
| 6 | `play` (M5, volume gauge) | M5, F2 | Play freely for 2–3 minutes, also fast runs and chords; Vol+ and Vol− (the ring gauge shows the volume for 1.5 s) | the gauge as described; `debug[11]` longest CapSense frame gap and `debug[12]` gaps over 5 ms tell where the slow touches come from. **Done** (122 s, 207 touches, with the band and setup mode): the chip sent 414 frames a second, but 2,240 gaps between read frames were over 5 ms (4.4 %), the longest 14.9 ms; touch-to-sound 4.1 ms median, 7.0 ms at 95 %, 12.9 ms max (2 touches over 10 ms). Cause: PB12 dips low only briefly before a frame, and the main loop polled it once a pass (up to 1.6 ms), so it missed edges. Fixed: an EXTI interrupt on the PB12 rising edge, as stock. `isr_max_cycles` 65,497 (22.7 %) with the click band and the handpan: M7 must render the drums with block-local state, like the handpan |
| 7 | `play` (EXTI edge) | F2 | As run 6: free play, then the band with the click and setup mode, then the volume | `debug[12]` (gaps over 5 ms) near 0, `debug[11]` under 5 ms; touch-to-sound under 10 ms on every touch (`debug[1]`). **Done** (105 s, 113 touches): no gap over 5 ms, the longest 3.3 ms; 479 frames a second (run 6: 414); touch-to-sound 4.1 ms median, 4.7 ms at 95 %, 4.9 ms at most (run 6: 12.9 ms); `isr_max_cycles` 63,343 (22.0 %) with the click band |
| 8 | `play` (M6, the dial) | M6, F13 | On USB. Hold "A" and, on each of pads 3, 4 and 7: rest the finger, then turn it slowly clockwise and back, then fast. Pad 3: the scale steps one per pad, wraps after Phrygian, the LED under the finger shows the scale color; play to hear it. Pad 4: the root moves one semitone per pad (a soft Ding each step), stops at ±12; the gauge. Pad 7 with the band on (pads 1 and 5): the click follows the tempo without a restart; slow = 1 BPM per 15°, fast = 5 BPM. A tap on pads 3, 4, 7 still works (finger lifts before it moves). Slide from pad 5 over its neighbors: the band does not start. Release "A" while still turning: the turn goes on, no notes | the value follows the finger without jumps (`debug[15]` largest frame jump, `debug[16]` steps); `debug[13]` seconds with the charger on and `debug[14]` seconds on USB (F13: should charge when the battery is below 3.92 V) **Done** (185 s, 386 touches): 267 dial steps, the largest change between two frames 3.8°; no CapSense gap over 3.3 ms; `isr_max_cycles` 57,082 (19.8 %); F13: the charger was on 183 of 184 s on USB at 3.90 V, so charging works. Touch-to-sound on pads 3.9 ms median, 4.9 ms at most; the 17.8 s in `debug[1]` came from the soft Ding of the root dial (counted from the first touch on "A"): fixed, only strikes from a touch count now. Frederik: dialing while holding "A" is awkward; on pad 7 the slide seemed to do nothing (the log shows slides from pad 7 over pads 8, 1, 2: likely the tempo changed without the band, so nothing was heard) |
| 9 | `play` (M6, settings) | M6 | On USB. Hold "A", tap pad 3 (opens the scale: LEDs 1..N), release "A", turn one finger anywhere on the ring: the scale follows (LED under the finger); tap "A" to close (no Ding). Hold "A", tap pad 4 three times (root +1, +2: a soft Ding each), release "A", turn: the gauge. Hold "A", tap pad 7 (the click starts; pads 1, 2, 6, 7 blink), release "A", turn slowly and fast; wait 4 s: the setting closes, the click stops (band off). Tap tempo: hold "A", tap pad 7 three times in a tempo. In an open setting a tap plays nothing | each step as described; the value follows the finger without jumps (`debug[15]`, `debug[16]`); `debug[1]` under 10 ms **Done.** Frederik: much better. Wants a clearer sign on the tempo dial that the turn does something, and no dial for the scale: a menu where each pad is a scale |
| 10 | `play` (M6, scale menu, tempo gauge) | M6 | On USB. Hold "A", tap pad 3: each pad shows its scale color, the current one bright. Tap other pads (with "A" held, then released): each picks its scale; tap "A" to close, play. Hold "A", tap pad 7, release, turn slowly and fast: the blinking gauge moves, its tip flashes on each step; rest the finger: pads 1, 2, 6, 7 blink. Root as in run 9 | each step as described; `debug[1]` under 10 ms **Done.** Frederik: the scale menu works like that. The tempo gauge should be the tempo display all the time, no second display |
| 11 | `play` (M6, one tempo display) | M6 | Hold "A", tap pad 7: the blinking gauge shows the tempo at once; release "A", turn slowly and fast (the tip flashes per step), rest the finger (the gauge stays); tap tempo with "A" held (the gauge jumps to the tapped tempo) | the gauge in every case; `debug[1]` under 10 ms **Done** (20 s, 13 dial steps): touch-to-sound 4.7 ms at most (the root Ding no longer counts); the largest dial change 1.9°; no CapSense gap, no errors; `isr_max_cycles` 54,634 (19.0 %). Frederik: M6 done, the tempo gauge, the root Ding and the root gauge are fine |
| 12 | `play` (M7, the band) | M7, F10 | First listen to the band WAVs on the Mac (see Built in M7). Then on USB, speaker: hold "A", tap pad 1 (the drum menu: orange), tap a pattern (drums on), tap it again (off), tap another; tap "A" to close. The same for the bass with pad 2 (blue). Hold "A", tap pad 5: the band starts (drums and bass). Play: a note on beat 1 or 3 moves the bass root; ornaments do not. Change the pattern while the band plays: no restart. Dial the tempo with the band on. Tap the Ding: louder than before? Double tap pad 5: everything stops | Frederik likes the drums and the bass and plays along; `isr_max_cycles` below 72,000 (25 %) with the densest patterns and many notes; `debug[1]` under 10 ms; `debug[17]` counts the notes that moved the bass root. **Done** (206 s, 276 touches): no errors; touch-to-sound 4.1 ms average, 6.1 ms at most; the bass root moved 22 times; `isr_max_cycles` 70,085 (24.3 %) with the band, the bass and the handpan, just under the limit. Frederik: the drums are quite nice, jamming along is fun; the bowed bass is in your face and annoying. Decision: a low handpan as the bass (an octave below the Ding), or no bass if that does not work |
| 13 | `play` (M7, low handpan bass) | M7 | First listen on the Mac: `build/host/band/bass_1.wav` … `bass_8.wav` and `band_1.wav` … `band_8.wav`. Then on the Orba as in test 12: drums and bass on, start the band, play along for a few minutes. Does the low handpan sit under your playing, audible on the speaker but not in your face? Does the root follow? Is the Ding loud enough? | Frederik keeps the bass (or drops it); `isr_max_cycles` below 72,000 (25 %), lower than the 70,085 of test 12; `debug[17]` root moves **Done.** Frederik: on the Orba, next to the notes, the bass did not sound like the same handpan. Cause: each bass note was damped at its length (a muted, plucked sound), struck at the edge, and the speaker drops its fundamental. Changed: it rings out, struck like a tap, one voice per pitch |
| 14 | `play` (M7, ringing bass) | M7 | As test 13: drums and bass on, start the band, play along; compare the bass with your own low notes and the Ding | Frederik: the same handpan? If not, the Ding's octave (D3..C#4) or no bass; `isr_max_cycles` below 72,000 (25 %) **Done** (159 s, 203 touches): no errors; touch-to-sound 4.0 ms average, 4.9 ms at most; the bass root moved 40 times; `isr_max_cycles` 55,980 (19.4 %, was 24.3 % with the bowed bass). Frederik: very nice, super fun. Wish: drums and bass follow how loud he plays, slowly (a rolling average), down to about −8 dB |
| 15 | `play` (M7, the band follows) | M7 | Drums and bass on, start the band. Play hard for a while, then softly for 10–20 s, then hard again. The band should come down and back up smoothly over a few beats, never with each single note. End while playing softly | Frederik: natural, not pumping; `debug[18]` the band level at the end (soft: near 80 = −8 dB); `isr_max_cycles` below 72,000 **Done** (137 s, 174 touches): no errors; touch-to-sound 4.0 ms average, 5.1 ms at most; the bass root moved 44 times; `isr_max_cycles` 60,077 (20.9 %). `debug[18]` 0: the band was at full level at the end (the last notes before the end were not soft enough to bring it down, or the run ended after hard playing). Frederik: it feels nice |
| 16 | `play` (M8, the ambience) | M8, F10 | On USB, speaker. Hold "A", tap pad 6 (green menu), tap pad 1 (rain fades in over 3 s), then pad 4 (crosses over to the ocean), then pad 4 again (fades out). Try each of the 8 under your playing. With an ambience on, start the band (drums and bass) and play: the ambience stays under the notes. Double tap pad 5 (panic): the band stops, the ambience plays on | Frederik: the level under the handpan fits; no clicks at the fades; `isr_max_cycles` below 72,000 (25 %) with the band, an ambience (also during a crossfade) and many notes **Done** (108 s, 145 touches): no errors; touch-to-sound 4.0 ms average, 5.5 ms at most; `isr_max_cycles` 90,662 (31.5 %): over the 25 % limit (test 15 without ambience: 20.9 %). Frederik: it sounds nice, but too loud in the mix; the noise should just be an add-on. Changed: 9 dB lower; the ambience load cut |
| 17 | `play` (M8, quieter, lighter) | M8, F10 | As test 16: each ambience under your playing, with the band; a crossfade while the band plays and you play many notes | Frederik: the ambience is an add-on, not a voice; `isr_max_cycles` below 72,000 (25 %) **Done** (186 s, 203 touches): no errors; touch-to-sound 4.0 ms average, 5.5 ms at most; `isr_max_cycles` 85,621 (29.7 %, was 31.5 %): still over the 25 % budget. Frederik: very nice, "this is soooo cool" |
| 18 | `play` (M9, load per part) | M9, F10 | On USB. The heaviest case for a few minutes: drums pattern 8 and bass pattern 8, start the band; an ambience on (rain and fireside have the most work), switch ambiences a few times (a crossfade runs two); play many notes, also chords with both hands; knock now and then | `isr_max_cycles` and `debug[19..22]` (the parts of the slowest block: drums and bass, ambience, handpan, limiter), `debug[23..26]` (the slowest of each part); the decision: optimize the most expensive part, or a new budget, before the reverb **Done** (103 s, 182 touches, no knocks): no errors; touch-to-sound 5.9 ms at most; `isr_max_cycles` 103,226 (35.8 %). The slowest block: drums and bass 19.0 %, ambience 4.6 %, handpan 11.4 %, limiter 0.8 %; each on its own at most: 20.3 %, 6.6 %, 11.4 %, 0.9 %. The band is the expensive part: each drum voice computes its strike noise for its whole tail, and the low bass voices ring about 13.6 s (to −80 dB) |
| 19 | `play` (M9, lighter band) | M9, F10 | The same busy case as test 18 (drums 8, bass 8, an ambience with crossfades, many notes and chords), and a few knocks | `isr_max_cycles` and `debug[19..26]`: the band part well below the 19–20 % of test 18; the total near or below 25 %. Frederik: the sound is unchanged **Done** (74 s, 141 touches, 4 bumps): no errors; touch-to-sound 4.1 ms average, 6.1 ms at most; longest loop pass 1.9 ms; no CapSense gap over 5 ms; `isr_max_cycles` 94,480 (32.8 %, was 35.8 %). The slowest block: drums and bass 13.0 %, ambience 4.4 %, handpan 14.6 %, limiter 0.8 %; each at most 16.6 %, 6.2 %, 15.5 %, 0.9 %. The band went down; the handpan went up (chords plus knocks: the bump adds its shell modes and three ringing notes). Frederik: during chords (pads 2 and 5) pad 1 lit green: two fingers moved the dial angle (up to 81.7° in one frame), so play mode showed the setup lights. Fixed |
| 20 | `play` (M9, the room sound) | M9, F10 | First listen on the Mac: `build/host/room/dry.wav`, `default.wav` (36 %), `full.wav` (100 %). Then on USB, speaker. Play: the room is on at 36 % from the start. Hold "A", tap pad 8 (the gauge, blue to purple), release "A", turn anywhere on the ring: the mix goes up and down (4 % a step); try 0 %, 36 % and 100 %. Hold "A", tap pad 8 twice: off (the tails ring out), on. Start the band at 90 BPM and listen to the echo on the dotted eighth; dial the tempo. Then the busy case of test 19 with the room at 100 %: drums 8, bass 8, an ambience, many notes and chords, a few knocks. Play chords: pad 1 stays dark | Frederik: the room fits the handpan, 36 % is a good start, 100 % is a wash, the echo fits the band; no clicks at on, off and tempo changes. `isr_max_cycles` at most 115,200 (40 %, ADR 0007), `debug[19..23]` and `[24..28]` the parts (the room about 5 %; the handpan and the band lower than in test 19 with `-O2`); `debug[1]` under 10 ms **Done** (95 s, 143 touches, 1 bump, no ambience): no errors; touch-to-sound 4.1 ms average, 5.5 ms at most; longest loop pass 1.6 ms; no CapSense gap over 5 ms; `isr_max_cycles` 57,648 (20.0 %, was 32.8 % with `-Os` and no room). The slowest block: drums and bass 6.3 %, ambience 0.1 %, handpan 4.4 %, room 8.3 %, limiter 0.9 %; each at most 6.4 %, 0.1 %, 9.0 %, 8.7 %, 0.9 %. `-O2` cut the band from 16.6 % to 6.4 % and the handpan from 15.5 % to 9.0 %. The room costs 8.7 %, more than the 5 % estimate (its delay lines are in SRAM1, slower than DTCM). Not measured: an ambience together with the rest (it was 6.2 % with `-Os`). Frederik, on the Mac and on the Orba: "very nice" |
| 21 | `play` (M10, vibration and settings) | M10, F8, F9, F10 | On USB, speaker. **Run 1:** the Orba starts with the defaults (the first start after stock). Hold "A" and press Vol+ three times (vibration high), let go. Play soft and hard notes, the Ding and the highest pad (8): the Ding pulses most, a soft high note least. Hold "A" and press Vol− once (medium). Change the scale (pad 3 menu), the root (pad 4), the tempo (pad 7), the room mix (pad 8), turn the drums and the bass on (pads 1, 2) and pick an ambience (pad 6). Hold Vol+ alone: the volume runs up; hold Vol− alone: it runs down, to 0 if you hold it; set it to about 80 %. Start the band and play the busy case of test 19 with the ambience on for a minute (the load with everything). End with both buttons, read the status. **Run 2:** turn the Orba off and on (without Vol+): the scale, root, tempo, room, drums, bass and vibration are back, the ambience fades in, the band is stopped, the volume is 60 %. Play a little, end, read the status | Run 1: `debug[29]` at least 1 (the last save at the end), `debug[30]` 0; `isr_max_cycles` at most 115,200 (40 %) with the ambience, `debug[19..28]` the parts. Run 2: `debug[31]` = 1. Frederik: the pulses feel right (strength by note, length), the settings come back **Done.** Status of run 2 (55 s, 92 touches; the read of run 1 was overwritten): settings loaded (`debug[31]` 1), 2 saves, none failed; no errors; touch-to-sound 4.1 ms average, 5.4 ms at most; longest loop pass 2.0 ms; no CapSense gap over 5 ms; `isr_max_cycles` 96,814 (33.6 %, under the 40 % of ADR 0007). The slowest block: drums and bass 12.7 %, ambience 5.2 %, handpan 6.4 %, room 8.4 %, limiter 0.8 %; each at most 12.9 %, 5.8 %, 7.7 %, 8.7 %, 0.9 %. Frederik: the settings came back; the note pulses feel "very nice" |
| 22 | `play` (M11, the final check) | M11, F1–F10, F13–F15 | Start on battery, then plug in USB after a few minutes; end on USB. **F1, F14:** each of the 9 notes; as many at once as you can (all ring); soft against hard; middle against edge; a quick lift against a finger that stays (it damps). **F2, F3:** tap "A": the Ding at once; hold "A" and touch a pad: the Ding stops without a click, the setup lights come. **F4, F5, F6:** with "A": pad 1 drum menu (pick, off), pad 2 bass menu, pad 3 scale menu, pad 4 root (tap +1, then dial), pad 5 band start and stop, double tap: panic, pad 6 ambience menu, pad 7 tempo (tap tempo, then dial), pad 8 room (off, on, dial); each shows its lights. "A" + Vol+ / Vol−: vibration. Vol+ / Vol− alone: the gauge; held: it runs. Chords in play mode: no setup lights. **F7:** the band with drums and bass; a note on beat 1 or 3 moves the bass; an ambience under it; the room. **F8:** play at off, low, medium and high. **F10:** the busy case (drums 8, bass 8, an ambience, room 100 %, chords): no distortion. **F15:** 5 knocks on the body play 5 bumps; 20 hard pad strikes and playing with vibration high play none. **F9:** change a setting, wait 5 s; at the end, power off and on: it is back | `isr_max_cycles` at most 115,200 (40 %); `debug[1]` under 10 ms; `debug[7]` bumps; `debug[13]` charger seconds and `debug[14]` USB seconds (F13); `debug[30]` 0; no errors. Frederik: every point as the PRD describes it, or a list of what to change. F11 (every voice rendered on the Mac first) and F12 (host checks) are met by M1–M10: 8 host checks pass **Not run:** Frederik checked these points during tests 1–21 and closed the PRD |

The touch rules are in `firmware/shared/touch.c` ([Touch and sound](#touch-and-sound)); `tools/test_touch.c` checks them
with signals from the logs (F12).

## Decision records

Taken with Frederik:

- **The handpan replaces the metronome controls.** The old PRD 0002 is parked as
  [experiment PRD 0002](../experiment-prds/0002-metronome-controls.md). Experiment PRD 0001 (secret hang drum mode)
  became this PRD.
- **PRD 0002 (learn the rest of the hardware) comes first.** It gives this PRD the settings storage, the CPU room,
  the CapSense timing, the motor PWM and the IMU.
- **Frederik's spec v2.0 is the source of this PRD.**
- **Strength, hold and position on the pad shape the handpan sound.** The spec leaves them out. They make the
  Orba play like a handpan, not like a keyboard.
- **No looper; pad 6 plays a natural ambience** (Frederik, after M7). 8 synthesized sounds (rain, water drops,
  waterfall, ocean, wind, fireside, night, forest) in a menu like the drums and the bass. A background that fits the
  meditative instrument better than a looper. Synthesized, because recordings do not fit the flash and need a
  license.
- **Vibration is off at the first start** and only comes on with "A" + Vol+; after that the saved level applies
  (Frederik, after M4).
- **The motor pulses on each note you play.** Lower and stronger notes pulse harder. The vibration level sets the
  top strength.
- **8 scales: Kurd, Celtic minor, Dorian, Equinox, Akebono, In, Hijaz, Phrygian** (see [Scales](#scales)). Pygmy,
  Integral and Amara overlap scales in the list (Pygmy is Celtic minor without the 4th, Integral has the steps of
  Equinox, Amara is a variant of Celtic minor). Dorian, In and Phrygian add their own colors. No major scale.
  [PRD 0028](0028-simpler-handpan.md) changed this: Mixolydian (a major scale) in place of Phrygian (later chromatic,
  PRD 0023), the 8 scales from bright to dark, Kurd still the default.
- **Play is required, and the band starts on the tap** (Frederik, M5; it replaced "the band joins on your next
  note"; [PRD 0009](0009-pad-layout-without-play.md) drops the play button: the drums or the bass on is the band). "A" + pad 5 starts the band at once, the lift of the tap is beat 1. The armed state is gone: touching "A"
  plays the Ding, so the Ding would have started an armed band whenever you opened setup mode. No tempo from the
  first notes: a free start would give a wrong tempo. The clock always counts bars silently, so the lights pulse
  with the tempo also without the band.
- **The bass menu sets only the bass complexity.** It picks 1 of 8 patterns. No octave shift: the bass stays in
  one fixed range below the Ding.
- **The drums are acoustic hand percussion: cajon, hand drum, shaker and clave.** They fit the handpan vibe. No
  kick, snare or hi-hat.
- **The drums are 8 fixed patterns, not Euclidean.** The drum menu picks one, sparse to dense. The patterns are
  simple and acoustic, so a random or tempo pick adds nothing. 8 patterns, one per pad.
- **Drums and bass are menus like the scale, not dials** (Frederik, after M6). "A" + tap pad 1 (2) opens the menu,
  a tap on pad k picks pattern k and turns the drums (bass) on, a tap on the lit pattern turns them off. On / off
  moved into the menu, because the opening tap no longer toggles. [PRD 0006](0006-menu-entry-toggles.md) brings
  the toggle back on the opening tap (Frederik); the picks in the menu stay.
- **A tap acts on the lift; a dial is a move of 15° without a lift.** The lift tells them apart at any speed. A
  time limit alone would turn a slow dial into taps. Tap tempo uses the touch times, so the later decision does not
  change the tempo.
- **The tempo dial is faster when you turn fast:** 1 BPM a step, 5 BPM a step below 80 ms from pad to pad. Tempo
  range 40–240 BPM.
- **Dial steps: clockwise is more.** One pad (45°) a step for the patterns, the scale and the root (one semitone a
  pad). 15° a step for the room mix and the tempo.
- **A note on beat 1 or 3 counts within a sixteenth on either side.** Early and late notes count, the offbeat
  eighths do not.
- **The bass is a low handpan** (Frederik after test 12; it replaced a bowed bass, which was in your face). The
  handpan voice an octave below the Ding: struck and fading, it breathes and sounds like one instrument. After
  test 13 it rings out and is struck like a tap: damped and struck at the edge, it sounded like something else. If it does
  not work on the Orba, the bass goes and pad 2 becomes free.
- **Play mode lights: one color for the whole handpan, pulsing very lightly with the tempo.** A pad you play
  lights purple and fades back to the glow.
- **A finger that stays on the pad damps the note, not a firm press.** PRD 0002 measured a light rest and a firm
  press only about 10 % apart, and a hard tap in the same range. The hold counts from 400 ms, longer than a hard tap
  (335 ms). A real handpan works the same way: a finger left on a tonefield damps it.
- **Only a note on beat 1 or 3 moves the bass root.** The 200 ms hold rule is gone: a hard tap stays on the pad up
  to 335 ms, and a hold now damps the note.
- **The pads lie clockwise in label order 1 to 8.** PRD 0002 measured the order, Frederik confirmed the direction.
- **The handpan firmware charges with the stock rule** ([ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md),
  accepted). It is as safe as stock 0.15.13: the charger IC is unknown, and stock has no temperature input either.
- **The bump uses a software threshold of 2.5 g and works while the motor runs.** The chip's tap detector found
  fewer than half of the knocks. The motor shakes the body by 0.16 g only.
- **The strike waits for the second frame of a touch** (Frederik, after M2). The larger of two frames is a much
  better strength than the first frame alone; it costs 2.2 ms on average.
- **On a seam the stronger pad plays** (Frederik, after M2). Two fingers on two pads still play both.
- **The bump threshold is 1.5 g** (Frederik, after M4 run 3). The touch guard tells pad strikes from knocks, so the
  threshold can sit just above handling (1.4 g). At 2.5 g only half of the softer knocks played.
- **Settings: "A" + tap opens, then dial without "A"** (Frederik, after M6 run 8). Dialing while holding "A" was
  awkward. The opening tap changes nothing; more taps with "A" held step the value (pad 4: +1 semitone, wrapping).
  The setting closes with a tap on "A" or after 4 s without a touch.
- **The tempo display is one blinking gauge** (Frederik, M6): 40–240 BPM around the ring, blinking with the clock,
  its tip flashing on each dial step. It replaced the blinking pads 1, 2, 6, 7 (one display, not two).
- **The scale is a menu, not a dial** (Frederik, after M6 run 9): "A" + tap pad 3, then a tap on pad k picks scale k.
  8 scales fit the 8 pads; a dial over 8 positions was harder than one tap.
- **The root dial plays a soft Ding at each new root, and the root shows as a gauge** (Frederik, M6 run 11).
- **Drums and bass follow how loud you play, by a rolling average, to −8 dB** (Frederik, test 14): not each note,
  so ornaments and accents do not make the band pump.
- **The bass breathes** (Frederik after the first M7 render). Two-bar patterns with steps without a strike; the
  notes ring out like handpan notes (after test 13, no damping). The drums stay as they are; variations come in [PRD 0005](0005-band-variations.md).
- **The notes lie in a zig-zag, like on a real handpan** (Frederik, after M7): the lowest tonefield on pad 4, near
  the player, then alternating sides up to the highest on pad 8. It replaced "pad k = scale note k" (clockwise up
  the scale), which was never in a spec. The menus still go by the printed label. The bump's sympathetic notes
  (the Ding, the fifth above it, its octave) are chosen by pitch, so they stay right.
- **One bump sound: the shell ring, for every knock.** A knock from below is hard to do in the hand or on the lap.
  The low "Gu" boom for a knock from below was
  [experiment PRD 0003](../experiment-prds/0003-gu-boom-from-below.md); [PRD 0010](0010-tak-from-below.md) plays a
  tak instead.
- **The settings save everything you set in setup mode.** The Orba comes back as you left it. The band never starts by itself, so a saved "drums on" plays only after you start the band. Since [PRD 0009](0009-pad-layout-without-play.md) the drums, the bass and the ambience come back off, with their last picks: the Orba always starts quiet.
- **No tilt or roll in this PRD.** The tilt filter of the spec and the other tilt and roll ideas move to
  [experiment PRD 0005](../experiment-prds/0005-tilt-and-roll-gestures.md).
- **A knock on the body plays the shell (bump).** The spec leaves it out. It adds a percussive sound that is not a
  note, as on a real handpan. It uses the accelerometer peak, not the tilt.

## Open questions

None. The values marked "proposal" are set by ear or on the Orba in their milestone.
