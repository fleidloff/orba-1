# 0009: The main loop is built for size, the audio interrupt for speed

- Status: accepted (Frederik, after PRD 0018: `orba` 1,268 bytes free, busy case 36.1 %, touch frames
  never late)
- History: first written for the parked PRDs of experiment PRD 0008 and 0009, then for PRD 0018
- Related: [PRD 0018](../prds/0018-hand-drums.md), [ADR 0006](0006-settings-in-flash-sector-3.md),
  [ADR 0007](0007-audio-load-budget-40-percent.md)

## Context

The images live in flash sectors 0–2: 48 KB. Sector 3 holds the settings (ADR 0006). The linker refuses a bigger
image. On main `play` uses 48,848 bytes and `orba` 48,800: 304 and 352 bytes are free. PRD 0018 (hand
drums) needs more.

Since PRD 0003 M9 every file is built with `-O2`. With `-Os`, GCC called the small per-sample functions instead of
inlining them, and the audio interrupt got slower (architecture.md, Build). The audio interrupt is at 35.7 % of its
40 % budget (ADR 0007).

The main-loop code (touch, controls, dial, LEDs, power, settings, the image itself) does not run per sample. `-Os`
makes these files about 3 KB smaller.

## Decision

We build the image and the main-loop files (`COLD` in `firmware/handpan/Makefile`) with `-Os`, and the files that run in the
audio interrupt (`HOT`: audio, modal, drums, bass, handpan, ambience, room, rain stick) with `-O2`, as before. The
Makefile links the `COLD` files first into one relocatable object (`gcc -r`), then links it with `HOT`.

## Options considered

- **`-Os` for the main loop (chosen):** about 3.4 KB free in `orba`, and the audio code is the same machine code as
  before (each `HOT` file is still compiled alone with the same flags).
- **`-Os` for everything:** smaller still, but the audio interrupt gets slower (the M9 lesson).
- **Make the new features smaller:** PRD 0018 needs about 2–3 KB; nothing else frees that much.
- **Take flash sector 3 for code and move the settings:** 16 KB more, but a new settings place, a migration of the
  saved settings and a risk to ADR 0006. Kept for later, when this is not enough.

## Consequences

- The flash is the next limit after the audio load: check `arm-none-eabi-size` after each change.
- The main loop may be a little slower. Watch `debug[3]` (the longest pass) and `debug[1]` (touch to sound).
- A new file goes into `COLD` or `HOT`: does it run in the audio interrupt?
- No format change: the settings and the status block stay as they are.
- PRD 0018 added `NOT_PER_SAMPLE` (`modal.h`): a function in an audio file that does not run per sample or per strike
  (start-up, a new sound, the main loop) is built with `-Os` too.
