# Looper architecture

How the looper (`firmware/looper`) is built. The hardware, the memory map, the start and end of an image and the rules
for firmware code are the same as for the handpan: [spec/handpan/docs/architecture.md](../../handpan/docs/architecture.md) and
[spec/hardware/hardware.md](../../hardware/hardware.md). This page has only what differs.

## Build and run

```bash
make -C firmware/looper                                       # build/fw2/loop.bin (test), looper.bin (daily), probe_store.bin
dfu-util -a 0 -s 0x08000000:leave -D build/fw2/loop.bin  # Orba in DFU (Vol+ at power-on): flash and start
python3 tools/read_status.py                             # after the test image ended (both volume buttons 2 s)
dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin   # back to the handpan
```

- The same flags and the same `COLD` / `HOT` split as `firmware/handpan` (ADR 0009, ADR 0010): the main loop `-Os` with
  link-time optimization, the audio files (`audio.c`, `mix.c`, `chip.c`, `voices.c`, `modal.c`) `-O2`.
- `loop` (image 60) is the test image: it ends after 20 minutes or with both volume buttons held 2 s, saves, and
  enters DFU. `looper` (61) is `loop.c` built with `DAILY`: no end, the watchdog, the crash restart.
  `probe_store` (62) is the flash test of sector 5 (PRD 0001 M0).
- `firmware/shared/` holds the modules both firmwares use: `audio`, `board`, `bump`, `capsense`, `daily`, `dial`,
  `imu`, `leds`, `modal`, `power`, `touch` and `link.ld`. `memmove` in `board.c` is for the looper (the handpan's link
  drops it).

## Modules

| Module | What | Checked by |
| --- | --- | --- |
| `looper` | the loop as notes on 16ths and the states of "A" ([ADR 0001](../adrs/0001-tap-acts-at-the-press.md)); `looper_tick` in the main loop returns the notes, the click, the loop start, the clear of an instrument, the clear. PRD 0002: a note's sound, the groove and its fill. PRD 0003: the bank of 8 patterns and the switch. PRD 0008: a hold clears the picked instrument (no undo); a free groove (no length) until the next take. PRD 0012: the gate of "A" (it acts 60 ms after its strike; a pad struck closer cancels it). PRD 0014: press entries after a held lead note (`LOOPER_PRESS` in `inst`, `vel` the step −3..3 as a signed byte, one a 16th), played as `LEV_PRESS`; the bank as version 4 only with one in it | `tools/test_looper.c` |
| `grooves` | the 8 drum grooves and their fills, in ticks of a 24th of a beat (PRD 0002); PRD 0007: 8 lofi grooves (8–15), a late snare and the drunk table | `tools/test_looper.c`, `tools/render_looper.c` |
| `menu` | the setup menus: open, pick, close with "A" or after 4 s (PRD 0002); the root and the tempo stay in `loop.c` | `tools/test_looper.c` |
| `keys` | the 8 scales, the zig-zag, the chords and their 8 tilts (HiChord), the tilt from gravity (a knock or a strike and the 80 ms after it do not count, PRD 0004); PRD 0007: the lofi open voicing, flat and right swapped; PRD 0010: the lofi root on its step; PRD 0011 and 0015: lofi voice leading in `keys_chord` (the upper notes move the least from the anchor, the I of the same tilt in 1st inversion, within `base + 7` .. `base + 24`; no memory of the chord before) | `tools/test_looper.c` |
| `bump` | shared with the handpan (`firmware/shared/bump.c`): a knock on the side or from below (PRD 0004) | `tools/test_bump.c` |
| `voices` | the 4 instruments (8 sounds each for bass, keys and lead, PRD 0002), the coin and the jump of a knock (drums 8 and 9, PRD 0004), the click, undo and clear in 8-bit voices; the arpeggio, the strum, the glide and the echo; a queue from the main loop to the audio interrupt. PRD 0007: the lofi world (the kit, 24 sounds, the chimes, the dip, 8 keys voices) and its texture over the mix (low-pass, wobble). PRD 0009: the reworked sounds, the 8-bit clap as 3 bursts, the lofi side knock a wood rattle, the click and the clears in wood; a sound's settings come from `def_of`; with `-DVOICES_AUDITION` (host only) `tools/render_looper.c` puts candidates in its place. PRD 0014: `voices_press`, a press step (−3..3) on the voice of a live or loop lofi lead note: 3 steps from its held level to full, 3 down to −36 dB under full | `tools/render_looper.c` |
| `chip` | the 8-bit voice of PRD 0026 with a rise, a hold while the finger stays, a release, vibrato and a pulse-width sweep; PRD 0002: two pulses at a ratio, 2-operator FM, a start delay, an arpeggio (the plucked string went in PRD 0009); PRD 0007: a sine, 3 resonators and a mallet, a low-pass, tremolo, breath, 3 dB steps and one pitch factor for all voices, in a loop of their own; looper PRD 0013: a steady voice skips the wobble (keeps the dip), an FM index that rises with the strength, a resonator that starts at another pitch stops its ring; looper PRD 0014: a press level per voice (`chip_press`) that glides in 30 ms, a release falls from it | `tools/render_looper.c` |
| `store` | the saved bank in flash sector 5, 2 slots of 64 KB; the old 16 KB slots read once ([ADR 0002](../adrs/0002-loop-in-flash-sector-5.md)) | `probe_store` on the Orba |
| `mix` | `audio_mix` for the shared `audio.c`: the voices (`AUDIO_PARTS` 2: the voices, the limiter); PRD 0007: `audio_lofi_max`, the slowest voices part in the lofi world | the status block |
| `loop.c` | the image: touches, "A", the menus, the dial, the lights, the tilt, daily use, save and load, the bank in SRAM1, the status and the log; PRD 0014: the press of each held lofi lead pad (`touch_press`) to the voices and the loop, and in `loop` the 3 sensors of a held note (kind 9) | the Orba |

## The flow of a note

1. `touch.c` reports a strike. `loop.c` makes the notes of the pad (`keys.c`; a lofi chord voice-led, PRD 0011, 0015), sends them with the picked sound to
   `voices_on` (you hear them at once) and to `looper_on` (recorded when the loop records). A knock (`bump.c`, PRD
   0004) goes the same way as drum 8 (the coin) or 9 (the jump).
2. While the finger stays on a lofi lead pad (PRD 0014): `touch_press` (shared `touch.c`, the sum of the pad's 3 sensors
   against its rest) gives a press step, −3..3; a changed step goes to `voices_press` and `looper_press`.
3. At the lift: `voices_off` and `looper_off` (the length in 16ths).
4. Every main loop pass, `looper_tick` crosses the 16ths of the loop and returns its notes (each with its sound) and
   the groove's hits; `loop.c` sends them to `voices_on` and `voices_off` as loop notes. At the end of a pattern with
   a switch waiting, it packs the pattern into the bank, takes out the next one and returns `LEV_SWITCH`; `loop.c`
   takes the new tempo, scale and root, and tells the voices the world of the pattern (PRD 0007: 1–4 8-bit, 5–8
   lofi). In a lofi pattern `looper_tick` plays every second 16th 2 ticks late.
5. The audio interrupt (750 Hz) takes the queued commands, renders the voices (new notes in the world in use), adds
   the lofi texture while that world plays, and limits the mix.

## Memory

- DTCM: about 29 KB of `.bss` (PRD 0009: the plucked string's 3 KB went), most of it the current pattern
  (`struct looper_data`, 16 KB), the rest the voices (each voice holds 3 resonators since PRD 0007).
- SRAM1: the bank of 8 patterns (`struct looper_bank`, 49,144 bytes) and the audio buffers, 49.7 KB of 64 KB.
- Flash: 49 KB of code of 64 KB (`looper` 50,132 bytes, PRD 0014).
- Sector 5: the saved bank, 2 slots of 64 KB.
- Audio load: the slowest block 104,992 of 115,200 cycles (91 % of the 40 % budget) with the sounds of PRD 0002
  (PRD 0004, test 1). The lofi world (PRD 0007) costs about the same on the host; its slowest block on
  the Orba is `debug[34]`.
