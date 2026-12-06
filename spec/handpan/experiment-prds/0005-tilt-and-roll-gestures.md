# Experiment PRD 0005: Tilt and roll gestures

- Status: idea. Was PRD 0004; moved here because Frederik does not know yet which gestures he wants.
  G2 (rain stick) became [PRD 0011](../prds/0011-rain-stick.md).
- Owner: Frederik
- Builds on: the IMU (LSM6DSL) and `imu_angles` from [PRD 0003](../prds/0003-handpan-with-9-notes.md) M7 and
  [PRD 0002](../prds/0002-learn-the-rest-of-the-hardware.md) L8; Frederik's specification "Orba Handpan Firmware
  v2.0" (section 9, the tilt filter); ideas from the PRD 0003 session
- Would touch (first guess): `firmware/handpan` (tilt and roll angles, the chosen gestures), `spec/handpan/docs/architecture.md`

## Problem

The IMU senses how you hold and move the Orba. PRD 0003 uses it only for the bump (a knock on the body). Tilt and
roll could shape the sound too, but no gesture is chosen yet.

You hold the Orba in your hands, on your lap or on a table. Each strike moves it a little. A gesture on tilt or roll
must not change the sound by accident while you play.

## Goal

1. Frederik picks the tilt and roll gestures that fit the music, from the options below.
2. The chosen gestures work on purpose and never by accident while you play: tilt the Orba forward and back and the
   sound gets darker and brighter (G1); roll it to one side and a rain stick runs while you hold it there (G2); play
   on your lap and no gesture changes the sound.

## Feasibility

- Known: the firmware reads the accelerometer and finds pitch and roll from gravity (`imu_angles`, PRD 0003 M7).
- Not known: how far the Orba moves while you play normally. First try: log the tilt and roll angles in the status
  block while Frederik plays, on the lap and on a table. That sets the dead zone and smoothing.
- The gyro is not needed, unless a chosen gesture needs it.
- If it becomes a PRD, each chosen gesture needs: a dead zone and smoothing; no change from a bump (PRD 0003); a
  change only in play mode, unless Frederik decides otherwise. Check: Frederik plays for 10 minutes and no gesture
  fires by accident.

## Options considered

| ID | Gesture | Sound | For | Against |
| --- | --- | --- | --- | --- |
| G1 | Tilt forward / back | master low-pass filter, 300 Hz to 12 kHz (from the spec) | darker and brighter with one move | continuous: each strike moves it, so it needs a dead zone and smoothing |
| G2 | Roll past about 30° to one side | rain stick: a stream of soft grains, the angle sets the density | meditative, fits a handpan session; the 30° threshold makes it a gesture you do on purpose | a new voice (noise grains). Now [PRD 0011](../prds/0011-rain-stick.md): a turn past 110° and a grain model, because the roll reaches −86° while you play |
| G3 | Roll left / right | band balance: left = more handpan, right = more drums and bass | practical; small moves by accident do no harm | not a sound of its own |
| G4 | Shake | a soft shaker sound on each shake | a real percussion gesture; a cheap noise voice | not tilt or roll; the firmware must tell a shake (repeated peaks) from a bump (one peak, PRD 0003) |

## Risks

- A gesture fires by accident while you play, most of all a continuous one (G1).
- A bump moves a tilt or roll value.
- A new voice (G2, G4) adds CPU load to the audio engine.

## Decision records

Taken with Frederik:

- **Tilt and roll move out of PRD 0003.** This includes the tilt filter of the spec. PRD 0003 keeps only the bump.
- **Tilt and roll are an idea, not a PRD.** Frederik does not know yet what to do with the gestures.

Taken with Frederik:

- **G2 becomes [PRD 0011](../prds/0011-rain-stick.md).** The rain stick runs when you turn the Orba past its side,
  with a grain model. G1, G3 and G4 stay ideas.

## Open questions

1. Which options do we build: G1, G3, G4? (G2: PRD 0011.)
2. G1: which angle is neutral, and which range maps to 300 Hz–12 kHz? Does the filter hold in setup mode?
3. G2: does the rain stick follow the tempo, or does it run free? (PRD 0011: it runs free.)
4. Does the neutral angle reset when the Orba starts, or is it fixed (the Orba flat on a table)?
