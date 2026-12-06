# Experiment PRD 0003: Gu boom for a knock from below

- Status: became [PRD 0010](../prds/0010-tak-from-below.md), with a tak instead of the boom: the
  small speaker does not play low frequencies. Split from [PRD 0003](../prds/0003-handpan-with-9-notes.md), open
  question on the bump sound
- Owner: Frederik
- Builds on: the bump of PRD 0003 (accelerometer peak, shell ring), the IMU knock data of
  [PRD 0002](../prds/0002-learn-the-rest-of-the-hardware.md), L8
- Would touch (first guess): `firmware/handpan` (bump detection, a second bump voice), the host render tool

## Problem

A real handpan has a hole on the bottom, the Gu. A hit near it gives a low boom. PRD 0003 has one bump sound, the
shell ring, for every knock.

## Goal

1. A knock from below plays a low "Gu" boom. A knock on the side still plays the shell ring.

## Feasibility

- The accelerometer shows the axis and the sign of the knock peak. PRD 0002, L8 records knocks; it must also
  record knocks from below and from the side, to see whether the direction is clear.
- The boom is one more synthesized voice: a low, short sine with a pitch drop. Render it on the Mac first.

## Options considered

- **Direction from the peak axis:** the largest axis of the peak picks the sound. Simple. A knock at an angle can
  pick the wrong sound.
- **Direction from the IMU tap detector:** the LSM6DS3 / LSM6DSL reports the tap axis and sign. No own code, if it
  is fast enough.

## Risks

- In the hand or on the lap, a knock from below is hard to do. The boom may be rarely played.
- A wrong direction plays the wrong sound, which feels random.

## Open questions

1. Is the knock direction reliable enough, from the PRD 0002, L8 data?
