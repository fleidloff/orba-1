# Experiment PRD 0006: Less hiss in headphones

- Status: parked. Was PRD 0008. Option A was built on the branch `feat/prd-0008-less-hiss` (pushed, not
  merged) and failed by ear: the hiss stayed, and the build added cracks
- Owner: Frederik
- Builds on: the mix and the volume of [PRD 0003](../prds/0003-handpan-with-9-notes.md), the stock volume tables in
  [hardware.md](../../hardware/hardware.md#audio-out-stock-hw-1)
- Would touch (first guess): `firmware/shared/audio.c`, `firmware/handpan/play.c` (option C)

## Problem

With studio headphones, a constant white noise (hiss) is audible, also when nothing plays.

- Our firmware sends exact zeros in silence. So the hiss comes from the analog path: the DAC (an unknown part on HW 1)
  and the amplifier.
- The volume is analog. `audio_volume` sets TIM3 CCR3 (PWM on PC8, 0..2047), and that sets the amplifier gain. The
  samples are not scaled.
- The handpan is low in the samples: a hard note peaks at 0.131 of full scale (about −18 dBFS, `render_handpan`).
  The band is not: drum hits peak near 0.5 (−6 dBFS, `render_drums`).

## Goal

1. At the same loudness, less hiss in headphones, in the music and in the pauses.

## Feasibility

What we tried (branch `feat/prd-0008-less-hiss`):

- A master gain of +5 dB before the limiter, and volume tables 5 dB lower (stock / 1.778, provisional: the curve
  CCR3 → dB is not measured). +9 dB was the first plan; drum hits would then go 3.5 dB into the limiter on every kick.
- Frederik compared it by ear with main, in studio headphones:
  - The hiss is about the same. So most of the hiss does not scale with the volume gain: it likely comes after the
    gain stage (the amplifier output). A louder mix with a lower gain cannot reduce that.
  - New cracks on some notes and when the volume changes. For the notes, the likely cause is the limiter: it drops
    its gain in one sample, so on a hard attack it clips like a hard clipper. With +5 dB it acts far more often. For
    the volume changes, the cause is not known (the new, lower PWM values?).

What the branch still has, if we come back to this:

- `firmware/handpan/probe_volume.c` (image 25) and `tools/volume_curve.py`: they measure the curve CCR3 → dB and the hiss per
  step from a recording of the headphone out. They need an audio interface (line in); Frederik has none.
- `audio_limit` in `audio.h` (the limiter, portable) and the mix checks in `tools/render_drums.c`.

How to find out where the hiss comes from, without an interface: with nothing playing, compare the hiss at volume 0
and at volume 100 by ear. The same hiss means it comes after the gain stage.

## Options considered

- **Option A: louder mix, lower analog gain.** Tried, see above. Against: no audible gain, cracks from the limiter.
  Not taken.
- **Option B: an inline headphone attenuator (hardware, 10–20 dB).** It lowers the music and the hiss together; then
  the Orba volume goes up. If the hiss comes after the gain stage, it does not rise with the volume, so the music
  wins. For: no firmware change. Against: an extra part on the cable.
- **Option C: mute the amplifier in silence (PB6).** When no note, tail, band or ambience plays for a few seconds,
  mute; unmute on the next sound. For: silent pauses. Against: no help while music plays; a mute can click.

## Risks

- Option C: a click at each mute and unmute, and the first note may start late if the unmute takes time.

## Open questions

1. Does the hiss stay the same at volume 0 and at volume 100 (by ear)?
2. Does stock 0.15.13 hiss the same at the same loudness? A short listening test with the stock backup answers it.
3. Does an inline attenuator (option B) fix it for Frederik's headphones?
