# 0011: Settings in flash sector 4, code in sectors 0–3

- Status: accepted (by Frederik, after PRD 0025 test 1)
- Related: [PRD 0025](../prds/0025-usb-audio-in.md) (M1, F11); supersedes [ADR 0006](0006-settings-in-flash-sector-3.md);
  changes the 48 KB limit of [ADR 0009](0009-main-loop-code-for-size.md)

## Context

- The images live in sectors 0–2 (48 KB). `orba` has 472 bytes free, `play` 16 bytes. The USB audio device of PRD
  0025 needs about 2.5 to 3.5 KB.
- The settings use 48 bytes, but take all of sector 3 (16 KB), because the flash erases only whole sectors.
- The F730 is specified for 64 KB (sectors 0–3). The die has the 512 KB map of the family: sector 4 is 64 KB at
  0x08010000. It reads as erased, but ST does not test it (hardware.md, "64 KB flash, not 512 KB").
- Each settings record has a format magic and a CRC. A bad record does not load; the firmware then starts with the
  defaults.
- An erase stalls all flash reads, so the code and its interrupts stop. The daily image erases only at the end of a
  muted run, after a feed of the watchdog (about 2 s, 1.4 s at the slowest LSI).

## Decision

We keep the settings in flash sector 4 (0x08010000): the same 64-byte slots, now 1,024 of them. The images may use
sectors 0–3 (64 KB). We take this only after `probe_settings` passes on the Orba: two full pattern passes and erases
without a bad word, a record that survives a power cycle, and an erase of the 64 KB well under 1.4 s.

## Options considered

- **Settings in sector 4 (chosen):** 16 KB more code. Untested flash can only lose the settings, never the code.
- **Make 3 KB of room in the 48 KB:** no feature is free to go, and the size steps (ADR 0009, ADR 0010) are done.
- **USB code in sector 4:** a bad bit in code crashes the daily image.
- **Settings in the W25Q40:** a mistake there breaks the way back to stock (hard rule: never write it).

## Consequences

- Images may grow to 64 KB. A 64 KB image overwrites sector 3, which now holds nothing of ours.
- The settings go back to the defaults once, at the first start of a firmware with this change (the old record stays
  in sector 3 and is not read).
- An erase happens once in 1,024 saves instead of once in 256, but takes longer (`probe_settings`, debug[10]).
- Restoring stock (`stock_flash64.bin`) writes sectors 0–3 only. Our records in sector 4 stay; stock does not read
  them.
- If sector 4 fails later, the Orba starts with the defaults each time. Then we go back to sector 3 and find the room
  for code elsewhere.
- The record format (`SET1`) does not change.
