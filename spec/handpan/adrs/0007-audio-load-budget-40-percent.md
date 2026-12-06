# 0007: Audio load budget of 40 % for the slowest block

- Status: proposed
- Related: [PRD 0002](../prds/0002-learn-the-rest-of-the-hardware.md) L5,
  [PRD 0003](../prds/0003-handpan-with-9-notes.md) F10, M9

## Context

PRD 0002 (L5) set 25 % of the 1.33 ms block as the limit for the audio interrupt. That number was a safety margin,
not a measured limit. The real limits are these: the interrupt must finish inside its block (100 %), and the main
loop must still read every CapSense frame and keep touch-to-sound under 10 ms (F2).

Measured on the Orba with everything playing (the band, an ambience, chords, knocks):

| Test | Slowest block | Touch-to-sound max | Longest loop pass | CapSense gaps over 5 ms |
| --- | --- | --- | --- | --- |
| 17 | 29.7 % | 5.5 ms | | 0 |
| 18 | 35.8 % | 5.9 ms | | 0 |
| 19 | 32.8 % | 6.1 ms | 1.9 ms | 0 |

At 33 % nothing got worse: touch-to-sound stayed near 4 ms on average, and no frame was lost. The room sound (M9)
adds about 5 % more. The firmware now builds with `-O2` and fused multiply-add, which should take back more than
that, but this is not yet measured.

## Decision

We allow the slowest audio block up to 40 % (115,200 cycles). 25 % stays the aim for normal playing. Over 40 %, we
make the expensive part cheaper before we add sound.

## Options considered

- **40 % for the slowest block (chosen):** leaves 60 % for the main loop. That is more than tests 17–19 needed,
  and it is a measured limit, not a guess.
- **Keep 25 %:** the room sound would need a smaller reverb (fewer combs, a lower rate) or fewer voices, for no
  difference the player can feel.
- **Up to 80 %:** too close to the end of the block. The main loop would get slow, and the touch-to-sound time
  would grow.

## Consequences

- The room sound can have a full Freeverb-style reverb and an echo.
- Each test with everything playing must still show the per-part load (`debug[19..28]` of `play`) and the
  touch-to-sound time, so we see when we come near 40 %.
- PRD 0003 F10 refers to this limit. PRD 0002 (done) keeps its 25 % as the measured state of that time.
