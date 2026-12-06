# 0006: Settings in internal flash sector 3

- Status: superseded by [0011](0011-settings-in-flash-sector-4.md)
- Related: [PRD 0002](../prds/0002-learn-the-rest-of-the-hardware.md) (L4, M5),
  [PRD 0003](../prds/0003-handpan-with-9-notes.md) (settings after power-on),
  [architecture.md, Memory](../docs/architecture.md#memory)

## Context

- PRD 0003 keeps scale, root, tempo, room sound, vibration, drums, bass and ambience over a power cycle: well
  under 48 bytes.
- The F730 guarantees 64 KB of flash: sectors 0–3 of 16 KB. Our images use about 7 KB.
- The W25Q40 holds the stock RAM code and has no backup yet. Writing it costs the quick way back to stock.
- A flash write must survive a power loss: a torn record must not load.

## Decision

We keep settings in sector 3 (0x0800C000): 256 slots of 64 bytes, each with a sequence number, the size, a CRC
(the STM32 CRC unit) and a format magic that is written last. A save appends; the sector is erased only when it is
full. The linker limits images to sectors 0–2 (48 KB).

## Options considered

- **Sector 3, append-only slots (chosen):** no backup needed, one erase per 256 saves, a torn write is ignored.
- **W25Q40:** 512 KB, but no backup yet, and a mistake there breaks the way back to stock.
- **Two sectors (2 and 3), ping-pong:** no settings loss in an erase, but images shrink to 32 KB. Upgrade path if
  the loss matters.
- **Upper 448 KB of flash:** outside the F730 specification.

## Consequences

- Images must stay under 48 KB.
- Restoring stock overwrites sector 3: the settings return to defaults after a round trip to stock.
- A power loss during the erase (once every 256 saves) loses the settings.
- A new settings layout gets a new `FORMAT` value; the loader can still read the old one.
