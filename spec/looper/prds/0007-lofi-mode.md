# Looper PRD 0007: lofi mode on patterns 5–8

- Status: done, checked by Frederik on the Orba (test 1), on `feat/looper-prd-0007-lofi`; the darker
  snare not heard on the Orba yet
- Owner: Frederik
- Changes: [looper PRD 0001](0001-looper.md) (the flat chord, the voicing and straight 16ths in lofi patterns),
  [looper PRD 0002](0002-sounds-and-grooves.md) (the sounds and grooves of a slot depend on the pattern),
  [looper PRD 0003](0003-eight-patterns.md) (patterns 5–8 are lofi: their lights, the tempo of an empty one),
  [looper PRD 0004](0004-coin-and-jump.md) (the knocks in lofi patterns)
- Touches: `firmware/looper/voices.c/h` (the lofi kit, 24 lofi sounds, the chimes, the tape dip, the texture),
  `firmware/looper/chip.c/h` (the lofi voice parts), `firmware/looper/grooves.c/h` (8 lofi grooves, the late snare),
  `firmware/looper/keys.c/h` (open voicing, flat and right swapped), `firmware/looper/looper.c/h` (the world of a pattern, the
  swing of recorded notes, 80 BPM), `firmware/looper/loop.c` (amber in the pattern menu, the world to the voices, the
  status block), `firmware/shared/audio.c/h` (the load in the lofi world), after `firmware/handpan` (the conga of the hand
  drums), `tools/test_looper.c`, `tools/render_looper.c`,
  `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`. README and `docs/` only when the looper is released.

## Problem

All sounds of the looper are 8-bit. Frederik wants a second sound world for slow, warm music: lofi, with laid-back
drums, lush keys and a texture of an old tape. The 8 setup pads all have a job (pads 1–4 the instruments, 5–7 scale, root and
tempo, 8 the patterns), so a new switch has no free place.

## Goal

1. Patterns 1–4 sound 8-bit, as today. Patterns 5–8 sound lofi. You pick the world when you pick the pattern.
2. A lofi pattern has a lofi drum kit, 8 laid-back grooves, 8 lofi sounds each for bass, keys and lead, lofi
   knocks, wider chords, swung recordings and a tape texture over the mix.
3. The looper works the same in both worlds: "A", the menus, the layers, undo, the save.

## Users

| User | Wants |
| --- | --- |
| Frederik | a slow lofi song next to the 8-bit songs, on the same Orba, without a new gesture |

## User stories

1. I hold "A" and tap pad 8. Pads 1–4 show white, pads 5–8 show amber. I tap pad 5 and tap "A". Pattern 5 is
   empty and the tempo is 80 BPM.
2. I open the drum menu and tap pad 1: a lazy boom bap plays, with a soft kick and a dusty snare a little late. I
   hear the music wobble a little, as an old tape.
3. I pick keys and play pad 4 with the Orba flat: I hear a Rhodes-like Cmaj7, wide, with the root low. I tilt to the
   right: the triad.
4. I overdub a bass line. It plays back with swing, so it sits with the lazy drums.
5. I knock on the side: wind chimes glide up through the scale. I knock from below: the whole mix bends down and
   comes back, as a tape that slows for a moment.
6. I switch to pattern 2: at the end of the bar, the 8-bit song plays with 8-bit sounds and no wobble.

## Scope

### In scope

- The world of a pattern: 1–4 8-bit, 5–8 lofi. No setting, no gesture, no saved field.
- A lofi drum kit of 8 drums and 8 lofi grooves.
- 8 lofi sounds each for bass, keys and lead, in the same slots as the 8-bit sounds.
- The texture over the mix in lofi patterns: wobble, low-pass.
- Lofi knocks: wind chimes on a side knock, the tape dip on a knock from below.
- Keys in lofi patterns: open voicing; flat plays the 7th chord, a tilt to the right the triad.
- Swing on the playback of recorded notes in lofi patterns.
- An empty lofi pattern starts at 80 BPM after an 8-bit pattern.
- Amber for patterns 5–8 in the pattern menu.

### Out of scope

- New scales. The 8 scales stay as they are.
- A gesture or a setting to pick the world, or more than 4 patterns per world.
- Samples. All sounds are synth voices, as in looper PRD 0002.
- Colors in play mode or the other menus.
- A reverb, unless the load leaves room ([The texture](#the-texture)).

## How it works

### The world of a pattern

- Patterns 1–4 (index 0–3) are 8-bit, patterns 5–8 (index 4–7) are lofi. The world follows the pattern that plays.
- The instrument and the sound slot stay global (looper PRD 0003). Slot k plays 8-bit sound k in an 8-bit pattern
  and lofi sound k in a lofi pattern. Groove k is 8-bit groove k or lofi groove k, by the pattern.
- A recorded note keeps its instrument and slot, as today. It plays in the world of its pattern.
- At a switch, a note that sounds keeps its sound until it ends. New notes take the new world. The texture fades in
  or out in 200 ms.
- A sound or drum menu plays its preview in the world of the current pattern.
- **No new save format.** Patterns 5–8 saved before this PRD play in lofi sounds from now on. The looper is still in
  test, so this is acceptable.

### The lofi drum kit

Drum k of the 8-bit kit becomes drum k of the lofi kit, so the roles of the pads stay similar:

| Drum | 8-bit | Lofi |
| --- | --- | --- |
| 0 | kick | kick: soft, round, a short pitch drop |
| 1 | snare | snare: dark and damped, more noise than tone |
| 2 | closed hi-hat | closed hi-hat: soft, dark |
| 3 | open hi-hat | shaker |
| 4 | low tom | low conga (from the hand drums of `firmware/handpan`) |
| 5 | high tom | rimshot |
| 6 | clap | finger snap |
| 7 | crash | ride |

### The lofi grooves

All lofi grooves swing their 16ths, and the snare plays a little late (a new field of a groove, in ticks of a 24th
of a beat). The swing and the late snare are proposals, set by ear in M2.

| Pad | Groove | Bars |
| --- | --- | --- |
| 1 | boom bap, lazy | 2 of 4/4 |
| 2 | jazzy: the ride in swung 8ths, a soft kick | 1 of 4/4 |
| 3 | half-time, slow and heavy | 2 of 4/4 |
| 4 | chillhop: shaker 16ths, rimshot | 1 of 4/4 |
| 5 | bossa: a rimshot clave, the low conga | 2 of 4/4 |
| 6 | drunk: hats and snare late by uneven amounts | 2 of 4/4 |
| 7 | sparse: kick and rimshot only | 1 of 4/4 |
| 8 | slow waltz | 1 of 3/4 |

- **Drunk:** each 16th of groove 6 has its own fixed delay from a table, so it sounds loose but each pass is the
  same.
- **The fill** (looper PRD 0002) in a lofi groove: rimshot and conga on the last count, the ride on the next beat 1
  (proposal).
- All other groove rules of looper PRD 0002 stay (the drum track of the loop, one at a time, saved per pattern).

### The lofi sounds

Small synth voices, warm and soft in the attack. Where `firmware/handpan` has a voice that fits (`modal.c`, the plucked
string, the handpan), the looper uses a copy.

| Pad | Bass | Keys | Lead |
| --- | --- | --- | --- |
| 1 | upright (plucked) | Rhodes (FM, tremolo) | soft flute |
| 2 | electric, fingered | Wurli (FM, a little bark) | muted trumpet |
| 3 | sub (sine) | felt piano | whistle |
| 4 | 808 with glide | warm pad (slow attack) | kalimba |
| 5 | muted pick | vibraphone | handpan |
| 6 | warm synth (low-passed) | soft organ with wobble | nylon pluck |
| 7 | fretless with glide | nylon strum | soft synth with glide |
| 8 | tape (sine, saturated) | string pad, warbly | music box |

- Sounds that are too alike get replaced by ear in M2 (PRD 0007 of `firmware/handpan`).
- All 8 sounds of an instrument have the same loudness by ear (rms within 2 dB as a first check, PRD 0019).
- The lofi kit, grooves and sounds have the same loudness as the 8-bit ones, so a switch of pattern does not jump in
  volume.

### The texture

Only in lofi patterns, over the whole mix:

- **Wobble:** a slow, small pitch drift of all voices, as an old tape (proposal: 0.5 Hz, ±10 cents, set by ear).
- **Low-pass:** a soft one-pole low-pass on the mix, so the top is dark (proposal: about 6 kHz).
- **Reverb:** only if the load leaves room. After M3, if the worst case leaves 10 % of the budget (11,520 cycles)
  and the RAM fits, a small room (a copy of `firmware/handpan/room.c`, at a lower rate) goes on keys and lead. If not, this
  PRD records the numbers, and a reverb waits for a later PRD.

### The knocks

The knock detection and the recording of looper PRD 0004 stay. A knock is still drum 8 or 9. In a lofi pattern:

- **Side knock (drum 8): wind chimes.** A fast glide up through the current scale and root: up to 6 notes, 25 ms
  apart, two octaves above the root, each a soft bell that rings about 1.5 s. A soft knock plays fewer and quieter
  notes (proposal). Cheap sine voices, not `modal.c`, so the load stays low.
- **Knock from below (drum 9): the tape dip.** The pitch of all voices bends down and back in about 0.4 s, as a tape
  that slows for a moment. The tempo does not change. A hard knock bends 1 semitone, a soft one less (proposal). It
  uses the wobble of the texture.
- Both are recorded into the loop as in looper PRD 0004. A recorded dip plays on each pass.

### Keys

In lofi patterns only:

- **Open voicing (drop-2):** the root plays one octave under the other notes. The second-highest of the other notes
  moves one octave down. A chord spans about 2 octaves, still 3 or 4 notes (Cmaj7: C3 G3 E4 B4). A change of chord
  still moves to the nearest voicing, so it does not jump. Changed by [looper PRD 0010](0010-lofi-chord-roots.md):
  the root is on its step (D3 to D4 for root D), so a higher step plays a higher chord. Changed by
  [looper PRD 0011](0011-voice-leading.md): the open voicing is the shape of the tonic only; the upper notes of the
  other chords move the least from the chord before (voice leading), within A3 to D5 for root D. Changed by
  [looper PRD 0015](0015-predictable-voice-leading.md): no open voicing is left; every chord moves the least from
  the tonic in 1st inversion (D3 F♯4 A4 C♯5), with no memory of the chord before.
- **Flat and right swapped:** flat plays what a tilt to the right plays in looper PRD 0001 (maj7 or m7). A tilt to
  the right plays the triad. The other 7 directions stay.
- A held chord that follows the tilt (looper PRD 0005) uses the same rules.
- Chromatic (scale 8) stays single notes.

### Swing of recorded notes

- In lofi patterns, recorded notes on every second 16th play late by a fixed amount: 2 ticks of a 24th of a beat
  (proposal, set by ear; the hip-hop groove of looper PRD 0002 uses the same). This applies to all instruments, the
  hand-played drums and the knocks. It does not depend on the groove.
- The loop still keeps steps. Only the playback is late. A live strike plays at once and is recorded on the nearest
  straight 16th, as today.
- 8-bit patterns stay straight.

### Tempo of an empty lofi pattern

- A switch from an 8-bit pattern to an empty lofi pattern sets the tempo to 80 BPM. Scale and root stay.
- From a lofi pattern to an empty lofi pattern, and to an empty 8-bit pattern, the rule of looper PRD 0003 stays (the
  tempo in use).

### The pattern menu

- Patterns 5–8 use amber in place of white: dim amber has notes, bright amber is the current one, a blink is the
  next one. Empty patterns stay dark. Patterns 1–4 stay white. The amber is the amber of the played notes of
  `firmware/handpan` (experiment PRD 0012).
- Play mode and the other menus do not change.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Patterns 1–4 play the 8-bit sounds, grooves and knocks; patterns 5–8 the lofi ones. Instrument and slot stay global; a recorded note plays in the world of its pattern. A note that sounds at a switch keeps its sound. |
| F2 | The lofi kit of 8 drums of [The lofi drum kit](#the-lofi-drum-kit), on drums 0–7. |
| F3 | The 8 lofi grooves of [The lofi grooves](#the-lofi-grooves), with swing, a late snare, the drunk table of groove 6 and a lofi fill. |
| F4 | The 24 lofi sounds of [The lofi sounds](#the-lofi-sounds). The 8 sounds of an instrument within 2 dB rms; the lofi world within 2 dB of the 8-bit world (sound 1, groove 1). |
| F5 | The texture in lofi patterns: wobble, low-pass; a 200 ms fade at a switch. None in 8-bit patterns. |
| F6 | In lofi patterns a side knock plays the wind chimes in the current scale and root, and a knock from below plays the tape dip, both by strength, both recorded as drums 8 and 9. |
| F7 | In lofi patterns, keys play the open voicing, flat plays the chord of a tilt to the right and a tilt to the right the triad; also for a held chord. |
| F8 | In lofi patterns, recorded notes on every second 16th play 2 ticks late (all instruments, hand drums, knocks). 8-bit patterns stay straight. |
| F9 | A switch from an 8-bit pattern to an empty lofi pattern sets 80 BPM. All other switches keep the rule of looper PRD 0003. |
| F10 | The pattern menu shows patterns 5–8 in amber (dim, bright, blink), patterns 1–4 in white. |
| F11 | Loops saved before this PRD load without a loss; patterns 5–8 play in lofi. |
| F12 | The audio load stays within 40 % (`isr_max_cycles` at most 115,200) in the worst case of each world: a groove, 4 keys notes, bass, lead, a knock, all voices of the most costly sounds. `loop.bin` and `looper.bin` fit the 64 KB of code flash. `make -C firmware/handpan` does not change. |
| F13 | The status block has the slowest audio block in a lofi pattern, the chimes and the dips. |
| F14 | Host checks: `test_looper.c` checks F1, F7–F11 (world by pattern, voicing and the swap, swing of playback, 80 BPM, lights, an old bank). `render_looper.c` renders the lofi kit, the 8 grooves, the 24 sounds, the chimes, the dip and a lofi song as WAVs in `build/host/looper/lofi/`, and checks the levels of F4. The load of F12 is measured on the Orba (the load test of `loop`): the Mac does not predict it. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F7–F11, F14 as failing host checks | they fail on `main` |
| M2 | the texture, the lofi kit, groove 1 and sound 1 of each instrument; a short lofi song as a WAV | Frederik listens on the Mac: is it lofi? |
| M3 | F1–F14 | the host checks pass, `make -C firmware/looper`, `make -C firmware/handpan` unchanged |
| M4 | the worst case of F12 on the Orba with `loop`; the reverb only if 11,520 cycles are free | the status block |
| M5 | test 1 on the Orba with `loop`: the user stories | Frederik, by hand |

## Built

On branch `feat/looper-prd-0007-lofi`, branched from `main` (with looper PRD 0004–0006).

- `chip.c/h`: the lofi voice parts: a sine (`CHIP_SINE`); 3 resonators of `modal.c` struck by a half-sine mallet
  (`CHIP_MODAL`, ratios, decays and levels per sound); a one-pole low-pass (`tone`); a tremolo (`trem`); breath noise
  (`breath`); volume steps of 3 dB (`curve`), so a decay sounds natural; `chip_pitch`, one pitch factor for all
  voices, taken once a block (the wobble and the dip). A voice that uses none of them keeps the 8-bit render loop. The
  lofi loop is one loop a kind, with the resonators in locals (half the cost of one shared loop on the host). A plucked
  string keeps its pitch: the upright and the muted pick do not wobble or dip.
- `voices.c/h`: the lofi kit, the 24 sounds, the chimes and the dip as in [How it works](#how-it-works);
  `voices_world`, `voices_chimes`, `voices_lofi`. The strength of a lofi note sets its gain on the
  8-bit strength curve; its volume steps are the decay. Glide on bass 4 (808) and 7 (fretless) and lead 7, the
  whistle an octave up, the strum on keys 7. The 8-bit arpeggio, octave bass and echo stay 8-bit. The voices render
  into a block buffer; in the lofi world the texture follows: the low-pass of the mix (6 kHz), the wobble (0.5 Hz,
  ±10 cents), both fading in or out in 200 ms.
- **No crackle** (Frederik, after the first build: "too much, not needed at all"). It is gone from the
  code, the checks and this PRD.
- **The snare darker and damped** (Frederik: "too harsh"): the noise clock 9 kHz → 6 kHz, its low-pass
  3.8 kHz → 2 kHz, the decay 165 ms → 120 ms (8 ms a 3 dB step); its gain up so the grooves keep their loudness
  (groove 1 still −36.8 dB(A)).
- **The lofi keys have 8 voices, the 8-bit keys 12** (`VOICES_LOFI_KEYS`): two open 4-note chords that ring over
  each other. With 12, the busiest lofi mix cost 160 % of the busiest 8-bit mix on the host; with 8 and the
  tightened loops, 94–98 %. A third chord within the ring of the first takes its oldest voices.
- `grooves.c/h`: 16 grooves (8-bit 0–7, lofi 8–15), `snare` (ticks later for the snare and the rimshot) and `drunk`
  (a fixed delay a 16th). The fill letters name the lofi drum of the same number (`t` rimshot, `l` conga, `x` ride).
- `looper.c/h`: `looper_lofi` (patterns 5–8), the groove of the pattern's world, the swing of the playback
  (`LOOPER_SWING` 2 ticks; the steps stay), 80 BPM (`LOOPER_LOFI_BPM`).
- `keys.c/h`: `keys_chord(..., lofi, ...)` and `struct held.lofi`: the swap and the open voicing (for root D: the root
  from A2 to G♯3; since looper PRD 0010 from D3 to D4).
- `loop.c`: the world goes to the voices with the pattern (`from_pattern`); the chime notes follow the scale and
  the root (two octaves over the keys' root, up the scale: D5 E5 F♯5 G5 A5 B5 in D Ionian); the pattern menu amber for 5–8; status `debug[34]` the slowest voices part in
  the lofi world (`audio_lofi_max` in `audio.c`), `[35]` chimes, `[36]` dips.
- After `firmware/handpan`: the conga's resonators are 3 of the 4 modes of the open tone in `firmware/handpan/drums.c`. `room.c` is
  not copied: see the load.
- **No reverb.** The 8-bit worst case on the Orba is 104,992 of 115,200 cycles (PRD 0004, test 1): 10,208 left, less
  than the 11,520 of [The texture](#the-texture). The lofi worst case costs about the same on the host. M4 gives the
  number on the Orba.
- The felt piano and the nylon (keys and lead) lost their low-pass: it cost a pass and changed little (the mallet
  makes them soft).

Host checks, all passed:

- `test_looper.c`, lofi section: the 8 lofi grooves (lengths, fills, all swing), the late snare of the boom bap (21 ms
  at 120 BPM), the drunk table; pattern 5 after pattern 1 at 80 BPM, the other switches keep the tempo; a recorded
  note on an odd 16th on time in pattern 1 and 42 ms late in pattern 5; an overdub on a swung 16th not twice; the open
  chords (Dmaj7 D3 A3 F♯4 C♯5 flat, the open triad right) and their range in all 7 scales, 8 steps and 9 tilts; a
  held lofi chord; the bank with pattern 5 saved and loaded. F10 (the lights) is in `loop.c`: only the Orba shows it.
- `render_looper.c`, WAVs in `build/host/looper/lofi/`: the 24 sounds start and end; bass all −35.6 dB(A) (8-bit
  −35.6), keys −34.5 to −34.2 (8-bit −34.4), lead −33.3 to −33.1 (8-bit −33.3), the loudest 400 ms; the kit
  −36.5 dB(A) (8-bit −37.7), groove 1 −36.8 (8-bit −35.7), the 8 grooves −36.7 to −42.4; the chimes from D5
  (587 Hz), a soft knock quieter; the dip 221.2 → 208.5 Hz (a semitone) and back; the wobble ±0.58 %; the busy mix
  peak 0.83, the song 0.42; no wobble in the 8-bit world; the
  busiest lofi mix 94–98 % of the busiest 8-bit mix on the host (wrong for the Orba, see test 1; the check went).
- `loop.bin` 47,828 bytes with the load test, `looper.bin` 47,444 bytes of 64 KB (32,868 before; without the crackle). DTCM `.bss` 32.7 KB (26.7 KB before;
  the voices are larger). SRAM1 unchanged. `make -C firmware/handpan` unchanged.
- The 8-bit render loop is the same code; on the host the 8-bit mix is about 3 % slower than on `main` (the block
  buffer, the shared volume step). M4 checks `isr_max_cycles` on the Orba in both worlds.

### Test 1 (`loop`)

Frederik played the checklist, mostly in pattern 5 with keys 7 (the nylon strum), bass and drums. The crackle was
too much (gone) and the snare too harsh (darker now). Two wishes for the looper went to
[looper PRD 0008](0008-clear-an-instrument.md). The load: `isr_max_cycles` **138,316 of 115,200**, `debug[34]`
(lofi) 135,487 = the slowest block of all; `audio_err` 0, so nothing was heard. The host said 98 % of the 8-bit
worst case; the Orba says about 133 %. The Mac does not predict the Orba's load.

For test 2, `loop` measures the load of each sound itself, at the start, before the audio runs (about 1 s):
each bass, keys and lead sound alone (keys with all their voices), the kit, the knocks, nothing, and the busiest mix
of each sound, in both worlds. Log kind 8, `debug[37]` its time. `looper` has no load test.

Test 2: power on with `loop.bin`, wait 5 s, end with both volume buttons held 2 s, read the status.

### Test 2 (the load test)

Cycles of a block (64 samples; the budget is 115,200), the slowest after the start; keys with all their voices (8-bit
12, lofi 8); the mix: all keys voices, bass and lead of that sound, the kit and the knocks struck every 21 ms.

| | 8-bit | lofi |
| --- | --- | --- |
| nothing | 2,052 | 3,396 |
| the kit | 41,776 | 58,608 |
| keys, FM (8-bit 1, 5, 7; lofi 1, 2) | 60,816–152,828 | 80,376–85,544 |
| keys, pulses (8-bit 3, 6, 8; lofi 4, 6, 8) | 60,532–78,016 | 41,580–42,608 |
| keys, resonators (lofi 3, 5, 7) | | 24,808–41,292 |
| bass or lead, FM | 14,836–15,072 | 13,968–14,324 |
| bass or lead, other | 5,512–8,280 | 7,332–10,328 |
| the mix, slowest sound | 222,696 (sound 5) | 176,564 (sound 2) |

- **FM is the costly kind in both worlds**: about 10,500 cycles a voice a block (165 a sample); the resonators
  about 5,100, a pulse about 5,000. The nylon strum (keys 7) is cheap. In test 1 the lofi keys may have been
  sound 1 or 2 (the Rhodes or the Wurli) for a while: the log does not record the sound.
- The 8-bit e-piano and music box with 12 voices pass the budget too (152,828 alone). The 8-bit worst case of
  test 1 of looper PRD 0004 (104,992) did not hold 12 FM voices.
- **Fix for test 3:** the sine of `chip.c` takes an integer phase and has no float compares (each costs the M7 a
  `vmrs` and a branch; the lesson of PRD 0008 of `firmware/handpan`). FM and the sine voices in both worlds get it. The
  same sound (all levels unchanged). The load test now also logs the block that starts the notes (`away` x 8).

### Test 3 (the load test with the new sine)

| | 8-bit | lofi |
| --- | --- | --- |
| keys, FM | 66,428–114,836 (was up to 152,828) | 54,724–59,892 (was up to 85,544) |
| keys, pulses and resonators | 23,312–78,588 | 24,856–42,296 |
| the kit | 43,536 | 52,788 |
| the mix, slowest sound | 184,668 (was 222,696) | 137,116 (was 176,564) |
| the block that starts the mix's notes | up to 215,008 | up to 159,536 |

- The sine took a quarter to a third off every FM voice. The lofi mix is now below the 8-bit mix for 6 of 8 sounds.
- Starting about 20 notes in one block costs 20,000–30,000 cycles more (about 1,000–2,000 a note).
- The mix of the load test (all keys voices held, the whole kit and both knocks struck every 21 ms) is harder than
  play: both worlds pass 115,200 in it. F12 asks for play: a groove, 4 keys notes, bass, lead, a knock. On
  these numbers that is about 100,000 in lofi with the Wurli. Test 4 measures it in play.

Test 4: pattern 5, keys sound 2 (the Wurli), fast chord changes over a groove, bass and lead, knocks, 1–2 minutes;
then `isr_max_cycles` and `debug[34]`.

### Test 4 (play)

2.2 minutes in pattern 5: 7 keys chords, 11 bass notes, 62 lead notes, 32 drum strikes, a loop of 3 layers and
30 notes over a groove; no knock. **`isr_max_cycles` 98,298 of 115,200** (85 %), `debug[34]` (lofi) 95,312, the
slowest block of all; `audio_err` 0. F12 is met in this play. Not covered: knocks (the chimes are 6 more voices, about
16,000 cycles in the load test) and a loop with many keys chords at once.

**M4 passed** (Frederik: "good enough"). If a later run passes 115,200, the fix is 6 lofi keys voices.

### Test checklist (image `loop`)

First listen on the Mac: `build/host/looper/lofi/song.wav`, then `groove_1..8`, `keys_1..8`, `bass_1..8`,
`lead_1..8`, `chimes`, `dip`.

1. "A" + pad 8: pads 1–4 white, 5–8 amber. Pick pattern 5: empty, 80 BPM.
2. Drum menu: the 8 lofi grooves, the snare dark and damped. The music wobbles a little.
3. Keys flat: a wide 7th chord. Tilt right: the triad.
4. Overdub bass and keys: they swing with the drums.
5. Knock on the side: chimes. Knock from below: the dip. Both come back in the loop.
6. Switch to pattern 1 and back: 8-bit, then lofi, no jump in volume.
7. Read the status: `isr_max_cycles` at most 115,200.

## Decision records

Taken with Frederik:

- **Patterns 1–4 are 8-bit, 5–8 lofi.** No gesture, no setting, no saved field, and the world shows in the pattern
  menu. The other options were a hold in the pattern menu (per pattern) or a gesture at power-on (global). Cost: 4
  songs per world.
- **A cheap texture: wobble, low-pass.** A reverb only if the load leaves room. The crackle went after the first
  build (Frederik: "too much, not needed at all").
- **The lofi kit: kick, snare, rimshot, closed hat, shaker, finger snap, low conga, ride.** Not the 8-bit roles in a
  softer version.
- **8 varied lofi grooves** (boom bap, jazzy, half-time, chillhop, bossa, drunk, sparse, waltz), all laid back.
- **Warm, mostly acoustic sounds**, with the handpan and a kalimba as leads.
- **Knocks: wind chimes on the side, the tape dip from below.**
- **Open voicing (drop-2), still 3 or 4 notes.** Not 5 notes (more CPU) and not only a low root.
- **Flat plays the 7th chord, right the triad**, in lofi patterns only.
- **A fixed swing for recorded notes**, not linked to the groove.
- **80 BPM for an empty lofi pattern after an 8-bit one.**
- **Amber only in the pattern menu.**
- **The scales stay.**

Proposals in this draft, for Frederik's review:

- **The lofi keys play 8 voices, not 12**, so the lofi world costs no more than the 8-bit one (taken in the build).
- **The upright and the muted pick do not wobble or dip**: a plucked string keeps its length (taken in the build).

- **The lofi kit takes the drum numbers of the 8-bit kit** (snare on 1, shaker on 3, ...), so hand-played drums stay
  on similar pads.
- **The swing of recorded notes applies to the hand-played drums and the knocks too**, so all layers swing alike.
- **The chimes are cheap sine voices**, not `modal.c`, because the load is near the limit.

## Open questions

1. **The load on the Orba** (M4). On the host the busiest lofi mix costs about the same as the busiest 8-bit mix,
   with 8 lofi keys voices. If `debug[34]` or `isr_max_cycles` passes 115,200, the next step is 6 lofi keys voices.
2. **Flat on the fifth step.** A tilt to the right gives maj7 on a major chord, so flat on G in C plays Gmaj7, not
   the G7 of the scale. Should flat play the 7th chord of the scale (Imaj7, ii m7, V7, vii m7♭5) instead?
