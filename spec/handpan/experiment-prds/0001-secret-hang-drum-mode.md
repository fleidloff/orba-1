# Experiment PRD 0001: Secret hang drum mode

- Status: became [PRD 0003](../prds/0003-handpan-with-9-notes.md)
- Owner: Frederik
- Builds on: the metronome grooves and pad controls ([experiment PRD 0002](0002-metronome-controls.md)), the drum synth
  (`firmware/handpan/drums.c`), the audio out
- Would touch (first guess): the pad input handling, a new hang synth next to `firmware/handpan/drums.c`, experiment PRD 0002

## Problem

Frederik wants to play along with the groove, not only listen to it. Today the pads only control the metronome.

## Goal

1. A hidden mode turns the 8 pads into a hang drum (handpan). You play it on top of the running groove.
2. The hang is tuned to a scale that sounds good with any combination of notes, for example Akebono.

## Feasibility

- **Entry:** double tap "A" at the main level. At the main level, "A" alone does nothing (experiment PRD 0002), so the gesture is
  free there. The same gesture leaves the mode.
- **Scale:** Akebono is a Japanese pentatonic scale: 1, 2, ♭3, 5, ♭6. In D: D E F A B♭. 8 pads cover more than
  one octave, for example A3 B♭3 D4 E4 F4 A4 B♭4 D5.
- **Sound:** a hang note is a few decaying partials. A handpan note has a fundamental, the octave and the fifth above
  the octave. A small modal synth (3 sine partials with an envelope per pad) is a first try. Check the CPU load and
  the polyphony next to the drums.
- **Try first:** render the 8 notes on the host, like `tools/render_drums.c`, and listen.

## Options considered

- **Option A: double tap "A".** Easy to remember, hidden. Against: a double tap is easy to trigger by mistake.
- **Option B: hold "A" for a long time.** No timing window. Against: a hold of "A" is close to the "A" + pad chord.

## Risks

- A double tap detection can delay the single "A" (back to the main level) in the sub menus.
- Hang notes and drums together can clip the audio out.

## Open questions

1. Which key and scale: D Akebono, or a different root that fits the grooves?
2. Is there a center "ding" note, and which input plays it?
3. Does the hang follow the groove's volume, or has it its own level?
4. Does the touch strength (CapSense) set the note volume?

<!--
How to use:
- Research for ideas not built yet. Numbered on their own, apart from spec/handpan/prds/.
- When Frederik picks it up, write a PRD and set the status here to "became PRD NNNN".
-->
