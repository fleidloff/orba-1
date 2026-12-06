# 0004: Synthesized drums (modal synthesis), no samples yet

- Status: proposed
- Related: [PRD 0001](../prds/0001-own-firmware-on-the-orba-1.md) (M4, M5), [firmware/handpan/drums.c](../../../firmware/handpan/drums.c)

## Context

The goal is an acoustic-sounding click and grooves. The STM32F730 has 64 KB of specified flash, shared with the
code. Samples would need the W25Q40 (and its backup first) or the untested upper flash. Recorded samples also need
a license.

## Decision

We synthesize every drum: a few decaying resonators (the modes of the wood, the drum head, the cymbal) struck by a
half-sine mallet pulse, plus filtered noise for snare wires and hi-hat. The sounds are tuned by ear on the Mac with
`tools/render_drums.c` before they go onto the Orba.

## Options considered

- **Modal synthesis (chosen):** a few hundred bytes of parameters, no license, every sound can be tuned, and it
  needs little CPU (not measured yet; the status block records the longest audio interrupt).
- **Samples in the W25Q40:** the most realistic sound, but it costs the quick way back to stock and needs a backup
  of the chip first.
- **Samples in the upper internal flash:** realistic, but outside the F730 specification.

## Consequences

- The sound quality depends on tuning. If Frederik finds it not acoustic enough, samples are the next step, and this
  ADR is superseded.
- A noise burst alone as the strike made the level jump from hit to hit (snare peaks 0.5 to 1.6). The mallet pulse
  fixed it: keep the strike deterministic.
