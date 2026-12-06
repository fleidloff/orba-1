# Looper ADR 0002: The loop and the looper's settings in flash sector 5, saved at power-off

- Status: proposed
- Changed by [looper PRD 0003](../prds/0003-eight-patterns.md): the bank of 8 patterns in 2 slots of
  64 KB in place of one loop in 8 slots of 16 KB
- Related: [looper PRD 0001](../prds/0001-looper.md) (The saved loop, test 0),
  [ADR 0011](../../handpan/adrs/0011-settings-in-flash-sector-4.md) (the handpan settings in sector 4),
  [hardware.md, Sector 5](../../hardware/hardware.md#sector-5-measured-looper-prd-0001-m0)

## Context

Frederik wants to go on with a loop the next day. A loop is up to 16 KB (2,000 notes of 8 bytes and a header). The
code fills sectors 0–3; the handpan firmware keeps its settings in sector 4, and both firmwares can be on the same
Orba one after the other. The W25Q40 holds the stock RAM code. Sector 5 (128 KB) is outside the F730
specification; M0 measured it: no bad bit, a 128 KB erase in 862 ms, a 16 KB save in 54 ms, a record that survives a
power cycle and a flash of `orba.bin`. While the flash programs or erases, flash reads stall, so the code and the
audio interrupt stop.

## Decision

We keep one block in sector 5, in append-only slots with a sequence number and a CRC (`store.c`). Since looper
PRD 0003 the block is the bank (`struct looper_bank`: the settings, the current pattern, 8 pattern headers and up to
6,000 notes, at most 49 KB) in 2 slots of 64 KB (magic `LOP2`); an erase comes every second save. Before it, the
block was one loop (`struct looper_data`, up to 16 KB) in 8 slots of 16 KB (magic `LOP1`); `store_load_old` still
reads the newest of those, until the first erase, and the loop becomes pattern 1. We save only at power-off, at the auto-off
and at the low-battery cut, after the sound has faded, and only when the loop or the settings changed. We never
write sector 4 or the W25Q40.

## Options considered

- **Sector 5, saved at power-off (chosen):** untested flash can only lose the loop. With 8 slots of 16 KB an erase
  came every 8th save; the bank of 8 patterns needs 2 slots of 64 KB, so an erase comes every second save: one save a
  day is still 55 years of 10,000 erases.
- **Sector 4, next to the handpan settings:** its 64-byte slots do not fit a loop, and a full-sector erase would put
  the handpan settings at risk.
- **Save while playing:** a save stalls the audio for 54 ms (an erase 0.9 s): a buzz.
- **The W25Q40:** never, it holds the stock code.

## Consequences

- A crash or a pulled battery loses the changes since the last power-off.
- The daily image feeds the watchdog right before a save: an erase takes 0.9 s of its 1.4 s.
- A new layout of the block needs a new format (`LOOPER_FORMAT`, `LOOPER_BANK`); the load refuses an unknown one,
  so the loop starts empty and the settings keep their defaults. Looper PRD 0014: version 4 (`LOOPER_BANK4`, press
  entries) is saved only when a press entry is in the bank; else version 3.
- A save of a full bank (49 KB) takes about 160 ms, an erase 0.86 s more: the daily image feeds the watchdog right
  before it.
