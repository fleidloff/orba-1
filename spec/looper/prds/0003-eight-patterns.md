# Looper PRD 0003: 8 patterns, picked on pad 8

- Status: done, checked by Frederik in daily use of `looper`. Built on `feat/looper-prd-0002-0003`, after
  [looper PRD 0002](0002-sounds-and-grooves.md) (Frederik asked for both at once); the save test (M3) and the checklist
  (M5) waived
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) (pad 8 did nothing; one loop is saved),
  [looper ADR 0002](../adrs/0002-loop-in-flash-sector-5.md) (8 slots of 16 KB become 2 slots of 64 KB)
- Builds on: [looper PRD 0002](0002-sounds-and-grooves.md) (the beat of a loop, the save format version 2),
  if it is built first
- Touches: `firmware/looper/looper.c/h` (the bank of 8 patterns, the switch, the note limit), `firmware/looper/loop.c` (the
  pad 8 menu, its lights, the settings of a pattern, save and load), `firmware/looper/store.c/h` (64 KB slots, the old
  16 KB slots read once), `firmware/shared/link.ld` (the bank in SRAM1), `tools/test_looper.c`,
  [looper ADR 0002](../adrs/0002-loop-in-flash-sector-5.md), [architecture.md](../docs/architecture.md) (memory),
  `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

The looper keeps one loop. For a song with a verse and a chorus, or for two song ideas, you must clear the loop and
lose it. Pad 8 in setup does nothing (PRD 0001).

## Goal

1. The looper keeps 8 loops, called **patterns**. All 8 are saved at power-off.
2. While a pattern plays, you pick the next one. It starts at the end of the one that plays, with no gap.
3. Each pattern keeps its tempo, scale and root, so a switch brings its key and its speed back.

## Users

| User | Wants |
| --- | --- |
| Frederik | to keep more than one song idea on the Orba, and to play a song with parts (verse, chorus) |

## User stories

1. I record a verse in pattern 1. I hold "A" and tap pad 8: pad 1 is bright white, the other pads are dark. I tap
   pad 2: it blinks. I tap "A" to close the menu. At the end of the verse the music stops, pattern 2 is empty
   (dim white), and the click has the tempo of the verse. I record a chorus.
2. Pattern 2 plays. I hold "A", tap pad 8, tap pad 1. Pad 1 blinks. At the end of the chorus the verse starts, on
   beat 1, in its own key and tempo.
3. I pick pattern 3 by mistake. I tap pad 2 (the one that plays): the blink stops, nothing changes.
4. I overdub a lead in pattern 2 and pick pattern 1. At the end of pattern 2 my overdub stays and pattern 1 plays.
5. I turn the Orba off. The next day the pattern I used last is back, stopped (dim green). The other 7 are in the
   pad 8 menu.

## Scope

### In scope

- 8 patterns; pad 8 with "A" held opens the pattern menu.
- The switch at the end of the pattern that plays.
- Tempo, scale and root per pattern (and the beat of PRD 0002, when built).
- The 8 patterns saved at power-off; the saved loop of PRD 0001 becomes pattern 1.

### Out of scope

- Copy a pattern into another one. An empty pattern stays empty (Frederik).
- A song mode (a chain of patterns that plays on its own).
- Clear all 8 patterns at once.
- A switch on the next bar or beat: the switch waits for the end of the pattern.

## How it works

### The pattern menu

Hold "A" until the pads flash white, then tap pad 8. The menu opens and works as the other menus: pad k picks
pattern k, a tap on "A" closes it (that tap does not change the loop).

| Light | Meaning |
| --- | --- |
| dark | an empty pattern |
| dim white | a pattern with notes |
| bright white | the current pattern, also when it is empty |
| blink | the next pattern: it starts at the end of the current one |

### The switch

| State of the current pattern | A tap on pad k (not the current one) |
| --- | --- |
| Play | pattern k starts at the end of the current pattern, on its beat 1 |
| Overdub | as in play; at the end, the overdub stays (as a tap on "A" there) |
| First take | waits until you close the loop with "A"; the new loop plays once, then pattern k starts |
| Stop or empty | pattern k at once, stopped (dim green) or empty (dim white) |

- A tap on the current pattern cancels a waiting switch. A tap on another pattern replaces it.
- If pattern k is empty, the current pattern plays to its end, then the music stops. Pattern k waits for "A": a tap
  records its first take.
- If pattern k has notes, it plays from its beat 1 at its own tempo, with its own scale and root.

### The settings of a pattern

- A pattern keeps its tempo, its scale and its root (and its beat, PRD 0002). A change in the tempo, scale
  or root menu changes the current pattern.
- An empty pattern keeps nothing: it starts with the tempo, scale and root in use (Frederik). Its first take saves
  them.
- The instrument, its sound (PRD 0002) and the volume stay global: they do not change at a switch.
- Undo, clear and overdub act on the current pattern only. A cleared pattern is empty (dark in the menu).

### Memory

Measured on `main`: the code uses 22 KB of the 64 KB of flash; DTCM holds 20.3 KB of `.bss`, the
16 KB of the loop in it; SRAM1 (0x20010000, 64 KB below the test log) uses 512 bytes.

- **The current pattern** stays where the loop is now (`lp.d` in DTCM, up to 2,000 notes), so `looper.c` plays and
  records it as today.
- **The bank** holds the 8 patterns packed, one after the other: each with its header (length, layers, tempo, scale,
  root, layer starts) and only its notes. It is 48 KB in SRAM1: about 6,000 notes of 8 bytes in all. Test 1a had
  38 notes, so the average of 750 notes a pattern is 20 times a real loop.
- **At a switch**, the current pattern goes into the bank and the next one comes out into `lp.d`: a RAM copy of at
  most 16 KB, well under 1 ms (to measure). No flash access, so the audio does not stall.
- **The limit:** a pattern has at most 2,000 notes, and all 8 together fit the bank. When the bank is full, a new
  note is not recorded, as at 2,000 notes today. Nothing recorded is lost.

### The saved patterns

- The saved block is the bank and the number of the current pattern, with the global settings: up to 48 KB.
- Sector 5 gets 2 slots of 64 KB in place of 8 slots of 16 KB: the sector is erased every second save (0.86 s at
  power-off, the watchdog fed before it, as now). A save of 48 KB takes about 160 ms. One save a day: 10,000 erases
  last 55 years.
- When, where and the CRC stay as in [looper ADR 0002](../adrs/0002-loop-in-flash-sector-5.md): at power-off, at the
  auto-off and the low-battery cut, only after a change, sector 5 only.
- **The old loop:** when sector 5 has no record of the new layout, the store reads the newest 16 KB record of PRD
  0001 (or PRD 0002) and loads it as pattern 1. The other 7 are empty. Nothing is lost.
- **At the start:** the current pattern comes back stopped (dim green), as the loop does now.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Pad 8 with "A" held opens the pattern menu. Pad k picks pattern k. A tap on "A" closes it without a change to the loop. |
| F2 | The menu lights: empty patterns dark, patterns with notes dim white, the current one bright white (also when empty), the next one blinks. |
| F3 | A switch from a pattern that plays or overdubs comes at its end, with no gap, on beat 1 of the next pattern. An overdub stays. In the first take, the switch comes after the first pass of the closed loop. From a stopped or empty pattern, the switch comes at once. |
| F4 | A tap on the current pattern cancels a waiting switch; a tap on another pattern replaces it. |
| F5 | A switch to an empty pattern stops the music at the end of the current pattern. The empty pattern keeps the tempo, scale and root in use; "A" records its first take. |
| F6 | Each pattern keeps its tempo, scale and root (and the beat of PRD 0002). A switch brings them back; a change in a menu changes the current pattern only. Instrument, sound and volume stay global. |
| F7 | Undo, clear and overdub change the current pattern only. |
| F8 | Up to 2,000 notes a pattern and about 6,000 for all 8. When full, a new note is not recorded; nothing recorded is lost. |
| F9 | All 8 patterns and the number of the current one are saved at power-off (ADR 0002 rules). At the start, the current pattern is back, stopped. |
| F10 | A saved loop of PRD 0001 or PRD 0002 loads as pattern 1; the other patterns are empty. |
| F11 | The audio load stays within 40 % at a switch; no audio error at a switch (status block). |
| F12 | `tools/test_looper.c` checks F3–F8 and F10 (switch timing in each state, cancel, empty pattern, settings, bank limit, pack and unpack, old block as pattern 1). |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F3–F8, F10 as failing checks in `test_looper.c` | they fail on `main` |
| M2 | the bank and the switch in `looper.c` (portable) | `test_looper.c` passes |
| M3 | `store.c` with 64 KB slots and the old 16 KB record read once; ADR 0002 updated | a save, a power cycle and a load with `loop` on the Orba (status block) |
| M4 | the pad 8 menu and its lights in `loop.c`; the switch time in the status block | `make -C firmware/looper`, the host checks, `make -C firmware/handpan` unchanged |
| M5 | Frederik plays it on the Orba (checklist below) | by hand |

### Test checklist (M5, image `loop`)

1. After the flash: the old loop is pattern 1 (pad 8 menu: pad 1 bright, the rest dark).
2. Pick pattern 2 while pattern 1 plays: pad 2 blinks, the switch comes at the end, the music stops.
3. Record pattern 2 in another scale and tempo. Switch back and forth: no gap, key and tempo follow.
4. Cancel a switch with a tap on the current pattern. Switch during an overdub.
5. Undo and clear in pattern 2: pattern 1 does not change.
6. End with both volume buttons held 2 s, power on again: the current pattern is back, the others in the menu.

## Built

On branch `feat/looper-prd-0002-0003`, after [looper PRD 0002](0002-sounds-and-grooves.md), while
Frederik was away. The "beat" of a pattern is the groove of PRD 0002.

- `looper.c`, `looper.h`: `struct looper_bank` (the format `LOO3`, the settings, the current pattern, 8 headers of
  140 bytes, 6,000 notes) and `struct pattern` (length, layers, count, groove, tempo in 0.1 BPM, scale, root, layer
  starts). The current pattern stays in `lp.d`; `pack` puts it into the bank (the notes after it move), `unpack`
  takes one out with its tempo, scale and root (an empty one keeps the ones in use). `looper_pattern(k)`: from a
  stopped or empty pattern the switch comes at once; from one that plays or overdubs it waits for the wrap of the
  pass (the exact time, so the next one starts on its beat 1 with no gap); after a first take it waits one played
  pass. At the switch an overdub
  ends and stays, a held note ends, the held notes of the loop stop (`LEV_ALL_OFF`), and `LEV_SWITCH` tells the
  image. A waiting switch also comes at once when the music stops. A new note is not recorded at 2,000 in the
  pattern or 6,000 in the bank. `looper_bank_size` packs and sizes the bank; `looper_bank_load` checks every
  pattern (a bad bank loads empty). A block of PRD 0001 or 0002 (`looper_load`) becomes pattern 1.
- `store.c`, `store.h`: 2 slots of 64 KB, magic `LOP2`; `store_load_old` reads the newest `LOP1` record of the 8
  slots of 16 KB. A slot that holds old records is not erased, so the first save of the new layout goes into a free
  slot or erases the sector. [Looper ADR 0002](../adrs/0002-loop-in-flash-sector-5.md) is updated.
- `loop.c`: the bank in SRAM1 (`.sram`, 49,144 bytes; with the audio buffers 49.7 KB of 64 KB). Save: the settings
  into the bank, `looper_bank_size`, `store_save`. Load: the bank, or else the old block as pattern 1. The scale and
  the root in use are copied into `lp` before each `looper_tick`; at `LEV_SWITCH` the image takes the new tempo,
  scale and root, and a finger still on a pad no longer ends a note. "A" + pad 8 opens the pattern menu: dark
  empty, dim white used, bright white the current one, the next one blinks (200 ms). Pad 8 is white in setup now.
  Status: `debug[26]` the slowest switch (µs, the whole `looper_tick`), `[27]` the current pattern, `[28]` the notes
  of all patterns, `[29]` switches, `[30]` what loaded (3 the bank, 1 an old block). Log kind 5: a switch.
- `menu.c`: pad 8 opens the pattern menu; pad k picks pattern k.
- `board.c`: `memmove` (only in `firmware/looper`; `firmware/handpan` does not need it).
- `probe_store.c`: a fixed record of 16,368 bytes, the erases expected from the slot size.
- `tools/test_looper.c` (123 checks, 30 new), `tools/render_looper.c` (the busiest mix: peak 0.40).

Not checked: everything on the Orba (M3, M5): the save of a full bank, the old loop as pattern 1, the switch time.

### Test checklist (image `loop`, with PRD 0002)

1. After the flash: the old loop is pattern 1 ("A" + pad 8: pad 1 bright, the rest dark).
2. Pick pattern 2 while pattern 1 plays: pad 2 blinks, the switch comes at the end, the music stops.
3. Record pattern 2 in another scale, root and tempo. Switch back and forth: no gap, key and tempo follow.
4. Cancel a switch with a tap on the current pattern. Switch during an overdub: the overdub stays.
5. Undo and clear in pattern 2: pattern 1 does not change.
6. End with both volume buttons held 2 s, power on again: the current pattern is back, the others in the menu.
7. Read the status: `debug[26]` (the switch time, µs), `debug[30]` 3 after the second start.

## Decision records

Taken with Frederik:

- **8 patterns, picked on pad 8 with "A" held.** Pad 8 did nothing before.
- **The next pattern starts at the end of the one that plays.**
- **An empty pattern stays empty.** No copy of the current one.
- **The menu shows the full patterns lit, the empty ones dark;** the current one bright, the next one blinks.
- **A pattern keeps its tempo, scale and root.** An empty pattern takes the settings in use.
- **An overdub ends at the switch** and stays.
- **"Pattern" is a loop of this PRD only.** The 8 drum beats of [looper PRD 0002](0002-sounds-and-grooves.md) are
  called "beats".

Proposed by Claude, for Frederik's review:

- **In the first take, the switch waits** until the loop is closed and has played once: a first take has no end yet.
- **From a stopped pattern, the switch comes at once,** and the new pattern waits stopped: there is no end to wait
  for.
- **One shared bank of about 6,000 notes,** not 8 × 2,000: 8 full loops (128 KB) do not fit the free RAM.
- **2 slots of 64 KB in sector 5** in place of 8 of 16 KB: the bank does not fit a 16 KB slot. An erase every second
  save, at power-off only.
- **Instrument, sound and volume stay global:** they are how you play now, not a part of the song.

Side changes, kept by Frederik:

- **Pad 8 is white while "A" is held**, as pads 6 and 7, so it shows that it has a menu now.
- **`memmove` in `firmware-2/board.c` only:** the bank moves its notes; `firmware/handpan` does not need it.

Taken by Claude while building, for Frederik's review:

- **PRD 0002 first, then this one** (the open question): this PRD keeps the groove of each pattern, and its save
  format (version 3) reads the blocks of both PRD 0001 and 0002.
- **A waiting switch comes at once when the music stops** (a double tap on the pattern that plays): a stopped pattern
  has no end to wait for.
- **The groove is a part of the pattern**, as its tempo: a switch brings it back. The sounds stay global.

## Open questions

None. (The order of PRD 0002 and 0003: 0002 first, see the decision records.)
