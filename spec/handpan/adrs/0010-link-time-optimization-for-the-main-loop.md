# 0010: Link-time optimization for the main-loop files

- Status: accepted (Frederik, after PRD 0023: `orba` 524 bytes free, `play` and `orba` checked on the
  Orba, touch to sound and the main loop as before)
- Related: [PRD 0023](../prds/0023-chromatic-mode.md) (F9), [ADR 0009](0009-main-loop-code-for-size.md),
  [ADR 0007](0007-audio-load-budget-40-percent.md)

## Context

PRD 0023 (chromatic mode) costs 635 bytes in `orba` and keeps the rain stick. On main, `orba` has 608 bytes free and
`play` 560. With chromatic mode, `orba` was 28 bytes over and `play` 468 bytes over. PRD 0023 F9 asks for 256 bytes
free in `orba`, `play` must fit, and no change a player can hear or see.

ADR 0009 builds the main-loop files (`COLD`) with `-Os` and links them into one relocatable object (`gcc -r`), then
links that with the audio files (`HOT`, `-O2`). GCC compiles each `COLD` file alone, so it cannot inline across files
or drop code that only one file uses.

Measured (GCC 16.2.0): other levers gave little. `-Oz` gives the same bytes as `-Os`. The per-strike
handpan functions with `-Os` give 92 bytes and run in the audio interrupt. Reusing the rain stick's low-passed gravity
for the tilt gave 72 bytes in `orba` (kept).

## Decision

We add `-flto` to the partial link of the `COLD` files. GCC optimizes the main-loop files together. The `HOT` files
are compiled as before, alone, with `-O2`: the audio interrupt keeps its machine code.

## Options considered

- **`-flto` for `COLD` (chosen):** `orba` 48,576 bytes (576 free), `play` 49,132 (20 free), with chromatic mode and
  the rain stick. One flag; `memset`, `memcmp` and `memcpy` in `board.c` must be `used` (LTO emits calls to them
  after it has dropped unused code).
- **`-flto` for everything:** could change the audio code and its load (ADR 0007). Not needed.
- **Drop the rain stick (about 1.9 KB):** Frederik wants to keep it (PRD 0023).
- **Rewrite code by hand (the 3 ring gauges of `play.c`, the octave flash):** about 100–200 bytes, a risk of visible
  changes, more work.

## Consequences

- The main loop may run a little faster or slower. Watch `debug[3]` (the longest pass) and `debug[1]` (touch to
  sound) in PRD 0023 M4.
- A bug from LTO would show in the main loop (touch, controls, LEDs, power, settings). PRD 0023 M4 checks `play` and
  then `orba` on the Orba.
- `play` has only 20 bytes free (4 after the chromatic register change): the next feature needs room again (for example the ring gauges, or flash sector 3).
- No format change: the settings and the status block stay as they are.
