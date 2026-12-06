# firmware/looper: the looper

A second firmware for the Orba 1: a looper. "A" is the loop button, as on a TC Electronic Ditto (tap: record, play,
overdub; double tap: stop; hold and release after 1.2 s: clear the picked instrument; double tap and hold: clear). Pads 1–8 play drums, bass,
keys (chords, changed by the tilt as on a HiChord, also while held) or a lead, in 8-bit sounds (8 each, 8 drum grooves). 8 patterns,
each with its tempo, scale, root and groove, are saved at power-off.
The root [CLAUDE.md](../../CLAUDE.md) applies too: its hard rules, the spec workflow, the hardware.

The looper PRDs: the looper itself, done, in [looper PRD 0001](../../spec/looper/prds/0001-looper.md) (was
experiment PRD 0013); 8 sounds for bass, keys and lead and 8 drum grooves in sub menus, done, in
[looper PRD 0002](../../spec/looper/prds/0002-sounds-and-grooves.md); 8 patterns (loops) picked on pad 8, each with its
tempo, scale and root, all saved, done, in [looper PRD 0003](../../spec/looper/prds/0003-eight-patterns.md); the
coin on a side knock and the jump on a knock from below, as in 8-bit mode of `firmware/handpan`, recorded into the loop
(no sparkle: the tilt is taken), done, in [looper PRD 0004](../../spec/looper/prds/0004-coin-and-jump.md); a held keys
chord follows the tilt at once (to find a chord by ear; the loop records the changes), done, in
[looper PRD 0005](../../spec/looper/prds/0005-chord-follows-the-tilt.md); a calmer long press on "A" (a white blink at
0.4 s for the menus, red only at 1.2 s, undo and clear at the release after 1.2 s), done, in
[looper PRD 0006](../../spec/looper/prds/0006-calmer-long-press.md); lofi mode on patterns 5–8 (1–4 stay 8-bit: a lofi kit
and grooves, 24 lofi sounds, chimes and a tape dip on the knocks, open chords, swing, a tape wobble), done, in
[looper PRD 0007](../../spec/looper/prds/0007-lofi-mode.md); a hold of "A" clears the picked instrument (in place of
undo) and a groove on an empty pattern sets no length, done, in
[looper PRD 0008](../../spec/looper/prds/0008-clear-an-instrument.md); a rework of all instruments of both worlds (first
the selection of 8 sounds per instrument, then how each sounds), done, in
[looper PRD 0009](../../spec/looper/prds/0009-rework-the-instruments.md); lofi chord roots that rise with the step (pads 2, 7, 1
and 8 played lower than pad 4; pad 8 now one octave over pad 4), done, in
[looper PRD 0010](../../spec/looper/prds/0010-lofi-chord-roots.md); voice leading for the lofi keys (the root on its step,
the upper notes move the least from the chord before, as minichord PR 147; always on, not in 8-bit; F3, F5, F6 replaced by PRD 0015), done, in
[looper PRD 0011](../../spec/looper/prds/0011-voice-leading.md); "A" counts only alone (a pad struck within 60 ms of "A"
cancels it; a held chord plus "A" still works), done, in [looper PRD 0012](../../spec/looper/prds/0012-a-alone.md);
lofi leads that come through the mix (a fast attack, less breath and vibrato, no tape wobble on held leads, an open
trumpet on pad 2, levels against the handpan in a song; the wobble ±6 cents), done, in
[looper PRD 0013](../../spec/looper/prds/0013-lofi-leads-in-the-mix.md); aftertouch (press harder on a held lofi lead note
and it swells up to full volume, lighter and it gets quieter down to −36 dB; the loop records it), done, in
[looper PRD 0014](../../spec/looper/prds/0014-aftertouch.md); predictable voice leading for the lofi keys (each chord
voiced towards the I in 1st inversion, no memory of the chord before, as reface-cp PRD 0016), done, in
[looper PRD 0015](../../spec/looper/prds/0015-predictable-voice-leading.md).

**Where we are:** looper PRDs 0001–0015 are done and on `main`. Frederik plays `looper` in daily use;
PRDs 0001–0003, 0011 and 0012 were closed by that daily use, their WAV and test
sessions waived. Checked on the Orba with `loop`: 0004–0006 (`isr_max_cycles` 104,992 of 115,200), 0007 (play 98,298),
0008, 0013 (93,224), 0014 (91,652; test 4: "perfect"), 0015 ("works for me"). 0009 was checked by ear on the Mac; its
Orba test waived (the load of the wood rattle over busy lofi keys is the first suspect if crackle shows). Looper ADRs
0001 and 0002 are "proposed", for Frederik's review.

## Read first

- [spec/looper/docs/architecture.md](../../spec/looper/docs/architecture.md): the looper's modules, the flow of a note, memory.
- [spec/looper/prds/0001-looper.md](../../spec/looper/prds/0001-looper.md): what the looper does, the decisions, the tests.
- [spec/looper/adrs/](../../spec/looper/adrs/): the looper's decisions (0001, 0002 "proposed", for Frederik's review).
- [spec/hardware/hardware.md](../../spec/hardware/hardware.md) and [spec/handpan/docs/architecture.md](../../spec/handpan/docs/architecture.md):
  the hardware, the memory map, the rules for firmware code, the development loop. Shared with `firmware/handpan`.

## Commands

```bash
make -C firmware/looper                  # build/fw2/loop.bin (test, image 60), looper.bin (daily, 61), probe_store.bin (62)
dfu-util -a 0 -s 0x08000000:leave -D build/fw2/loop.bin   # Orba in DFU (Vol+ at power-on)
python3 tools/read_status.py        # status block and log_60.csv, after loop ended (both volume buttons 2 s)
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/looper -Ifirmware/shared tools/test_looper.c firmware/looper/looper.c \
  firmware/looper/grooves.c firmware/looper/menu.c firmware/looper/keys.c firmware/looper/chromatic.c firmware/shared/modal.c \
  -o build/host/test_looper -lm && build/host/test_looper   # "A", the first take, quantization, chords, tilt, menus, grooves, patterns, knocks, a held chord, the clear of an instrument, a free groove, voice leading, "A" alone, the press in the loop
cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -DVOICES_AUDITION -Ifirmware/looper -Ifirmware/shared tools/render_looper.c firmware/looper/voices.c \
  firmware/looper/chip.c firmware/looper/looper.c firmware/looper/grooves.c firmware/looper/keys.c firmware/looper/chromatic.c \
  firmware/shared/modal.c -o build/host/render_looper -lm && build/host/render_looper   # sounds, grooves, a song, coin and jump, keys sweep: WAVs in build/host/looper/; with an argument N: round N of the audition set in build/host/looper/audition/ (looper PRD 0009; a round is never overwritten); N leads: only the lofi leads and their candidates, alone and in a song (looper PRD 0013); press.wav (looper PRD 0014)
python3 tools/audition.py           # the listening page on http://127.0.0.1:8009, feedback to spec/looper/prds/0009-feedback.json (looper PRD 0009, 0013 from round 4)
```

The checks before a push: `make -C firmware/looper`, the 2 host checks above, and `make -C firmware/handpan` (it must not
change). After a change in `firmware/shared/`: also the handpan's host checks in the root [CLAUDE.md](../../CLAUDE.md)
(`tools/test_touch.c` checks the press of looper PRD 0014).

## Rules

- `firmware/shared/` holds the modules both firmwares use: `audio`, `board`, `bump`, `capsense`,
  `daily`, `dial`, `imu`, `leds`, `modal`, `power`, `touch`, `link.ld`. Each firmware has its own `mix.c`. A change there changes the handpan too. A module that must differ
  moves into `firmware/looper/` as a copy.
- The looper writes flash sector 5 only ([looper ADR 0002](../../spec/looper/adrs/0002-loop-in-flash-sector-5.md)). Never
  sector 4 (the handpan settings) or the W25Q40 (the stock code).
- After a session with `loop`, ask Frederik for his daily firmware: `build/fw2/looper.bin` or `build/fw/orba.bin`.
  Ask him to read the status before he flashes it: the daily image overwrites the log.
- Give Frederik a short checklist for a test on the Orba, not a long table row.
