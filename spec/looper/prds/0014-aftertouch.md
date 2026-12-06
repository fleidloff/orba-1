# Looper PRD 0014: Aftertouch, a press that changes a held note

- Status: done, checked by Frederik on the Orba (test 4: "perfect")
- Owner: Frederik
- From: [looper PRD 0013](0013-lofi-leads-in-the-mix.md), open question 1
- Changes: [looper PRD 0001](0001-looper.md) (a held note keeps the level of its strike),
  [looper ADR 0002](../adrs/0002-loop-in-flash-sector-5.md) (the saved block gets a new version, if the loop records
  the press)
- Touches: `firmware/shared/touch.c/h` (the press of a held pad), `firmware/looper/loop.c` (the press to the voices, a log kind),
  `firmware/looper/looper.c/h` (the press in the loop, the saved format), `firmware/looper/voices.c/h` and `chip.c/h` (the level
  of a held voice changes smoothly), `tools/test_looper.c`, `tools/render_looper.c`, `tools/read_status.py` (the new
  log kind), `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`

## Problem

A held note of bass, keys or lead keeps the level of its strike. Frederik wants to change it while the note sounds:
press harder, the note gets louder. That is aftertouch on a keyboard.

Facts:

- The pads see contact area, not force (PRD 0003). A light rest reads about 304, a firm press 328–344, a hard tap
  336–360. A press is about 10 % over a rest.
- Today `touch.c` takes the strength from the first two frames of a touch. After that it follows the pad only for the
  lift and the damp (400 ms). It keeps the peak, but nothing uses it.
- The reading differs per finger and per place on the pad. A finger that rests after a hard tap reads less than the
  tap. So the reference of a press cannot be the strike; it must be the rest after it.
- A loop note is 8 bytes: its step, its length, its sound, its pitch, its velocity. It has no room for a change of
  level over time. A layer holds 2,000 notes, the bank 6,000.
- `touch.c` is shared with the handpan (`firmware/shared/touch.c`, the rule in `firmware/looper/CLAUDE.md`). The handpan does
  not need the press.

## Goal

1. I hold a lead note and press harder: the note swells. I ease off: it goes back. I make the finger lighter: it gets
   quieter (Frederik after test 1). Bass and keys do not react to a press (Frederik after test 1). From any strike a
   full press reaches full volume and a light finger almost silence (Frederik after test 2). Only in lofi; the 8-bit
   lead stays without, more 8-bit in style (Frederik after test 3).
2. A finger that only rests changes nothing: no swell by accident.
3. The loop plays back what I played, the swell too.

## Users

| User | Wants |
| --- | --- |
| Frederik | to shape a long lead note or a chord with the finger, as on a keyboard with aftertouch |

## User stories

1. I strike a lead pad and hold it. The note sounds at the strike's level. I press harder: it swells. I ease off: it
   falls back to the level of the strike. I make the finger lighter: it gets quieter.
2. ~~I hold a keys chord and press: the whole chord swells.~~ Dropped after test 1: lead only.
3. I record a lead note with a swell. The loop plays the swell back.
4. I strike and rest my finger lightly. The note sounds as today.

## Scope

### In scope

- M1: a log of the contact area while Frederik presses held notes on the Orba, to find what a press reads.
- The press on held lead notes in the lofi world (bass and keys dropped after test 1, the 8-bit world after test 3).
- The press in the loop (Open question 1).

### Out of scope

- Drums and the knocks (hits, nothing is held). Bass and keys (Frederik after test 1). The 8-bit lead (after test 3).
- A press that changes the pitch (a bend) or the tilt's work.
- The handpan in `firmware/handpan`.
- A press that changes the tone (brighter when harder). Level only first; the tone is an idea for later.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | `loop` logs the contact area of each held pad of bass, keys or lead every 20 ms for the first 4 s of the touch, as a new log kind. `read_status.py` writes it to the CSV. **Built:** kind 9, the 3 sensors apart, the center signal and the press step. |
| F2 | The rest of a touch is its lowest contact area from 50 ms to 150 ms after the strike (proposal; M1 sets the window). The press is the contact area over the rest, in steps (proposal: 4 steps over the range M1 finds). A change of less than one step plus a margin (proposal: half a step) does not count, so the noise does not flutter. **Set from M1:** the contact area is the sum of the 3 sensors of the pad (the inner one less the center signal); the rest is its mean from 300 to 400 ms after the touch began, then fixed; 3 steps up and 3 down. **After test 2:** the steps are thirds of the way from the rest to a full press (a sum of 720) and to a finger about to lift (a sum of 220), each way at least 30 % of the rest; **after test 3** the way down starts 25 % under the rest (a finger relaxes after a hard strike); a step changes at the middle of each third with a margin of 5 % of the way (test 2: a light rest of 230–460 pressed +85 to +200 %, a firm one of 500–750 +14 to +47 %, so steps in % of the rest made a soft note jump to step 3 at once). A step under 0 counts after 100 ms, so the lift (the sum falls within about 100 ms) does not make a note quieter. `touch_press` in `firmware/shared/touch.c`. |
| F3 | A press step raises the held note's level (proposal: +2 dB a step, at most +6 dB over the strike). Easing off takes it back down, never under the level of the strike. **Built:** +2 dB a step, 3 steps. **After test 1:** also 3 steps down, −2 dB each (to −6 dB) when the finger gets lighter than its rest. **After test 2:** 3 steps up to full volume (the held level of a strike at strength 1), 3 steps down to −36 dB under full, each a third of the way in dB; a hard strike cannot get louder. |
| F4 | The level moves smoothly to the new step (proposal: 30 ms), with no click. The level of the release starts from where the press left it. |
| F5 | ~~A keys chord takes the press of its pad for all its notes. A held chord that follows the tilt (looper PRD 0005) keeps the press.~~ Dropped after test 1: only the lead takes a press. |
| F6 | The loop records the press changes of a note at 16th steps: one change at most a 16th a note, only when the step changes. It plays them back at the same steps (Open question 1). |
| F7 | A loop saved before this PRD loads and plays as before. The saved block gets a new version if F6 changes it (ADR 0002). |
| F8 | The audio load stays under the limit of looper PRD 0007 (115,200 cycles) with every held voice pressed. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1 in `loop`; Frederik presses held notes (checklist below) | the CSV shows the rest and the press of each pad; F2's numbers set from it, or the PRD stops here if a press cannot be told from a rest |
| M2 | F2–F8 as failing tests (the press steps from a recorded M1 touch, the swell in a WAV, the loop) | they fail on `main` |
| M3 | F2–F8 | the 3 host checks, `make -C firmware/looper`, `make -C firmware/handpan` unchanged |
| M4 | Frederik plays `loop` on the Orba | by hand; the load from the status |

### Test on the Orba (M1)

1. Flash `loop`. Pattern 5, lead.
2. Pads 1, 4 and 8, three times each: strike, rest 1 s, press hard 1 s, rest 1 s, lift.
3. The same with a light finger, and once at the edge of a pad.
4. Both volume buttons 2 s, then read the status.

## Progress

| M | What happened |
| --- | --- |
| M1 | Frederik: M1 first, then the build. Run 1 (`loop` kind 9: the contact area of the strongest sensor every 20 ms; 27 touches: pads 1, 4, 8, three each hard, light and at the edge; touches lasted about 2 s; `build/device/log_60_prd0014_m1_run1.csv`): **(1) a ceiling.** Each pad stops at about 350–380 (pad 1 363–380, pad 4 349–358, pad 8 346–364). A firm rest or a hard strike is already near it: pad 4 with a flat finger went 349 → 350 when pressed, hard strikes gained 0–43. **(2) A creep.** A resting finger rises 0–44 from 50–150 ms to 600–900 ms (up to 73 at the edge): as large as many presses, so F2's rest window would swell by accident. **(3) Light strikes press well:** +27 to +102 over the rest. Noise in a steady rest: sd 0–8 in the middle of a pad, 10–25 at the edge. The chip reads up to 1199, so the ceiling is the finger covering one sensor, not the chip. Frederik: one more log, with the 3 sensors apart, to see if their sum has more room |
| M1 | Run 2: kind 9 logs the 3 sensors apart (`away` inner, `right` outer toward the next pad, `length` outer toward the previous pad, `dir` the center signal); 27 touches as in run 1 (`build/device/log_60_prd0014_m1_run2.csv`). Each sensor stops at its own ceiling (316–370), but the **sum of the 3 goes on rising**: a press adds +100 to +245 over the rest (12–38 %), the strongest sensor alone 0 to +56. Noise of the sum in a steady rest: sd 3–18 (0.4–2.6 %). The sum still creeps in the first 0.5 s: +25 to +80 firm, up to +240 light. **M1 passed:** a press can be told from a rest by the sum, with the rest taken from 300 ms on (F2). The rule of F2 on all 27 touches: no step during the rest, a step from the start of each press, back at the lift |
| M2 | Failing tests (they do not build on `main`): `tools/test_touch.c` (3 touches of run 2 replayed, a resting finger with a creep of 5 % and noise of 2 %, the center signal, easing off), `tools/test_looper.c` (one entry a 16th, the playback at its 16th, not twice in the pass it was recorded, a press in the first take, cleared with its instrument, the saved versions), `tools/render_looper.c` (`press.wav`, `lofi/press.wav`: +6 dB, back to the strike's level, the glide, the release, a keys chord, the loop's swell) |
| M3 | Built: `touch_press` (shared; the handpan images byte for byte as on `main`, the linker drops it); `loop.c` sends a changed step to the voices and the loop, also after a chord follows the tilt; `chip.c` a press level per voice that glides with a time constant of 30 ms; `voices.c` the press of a live or loop note, keys and the arpeggio too; `looper.c` press entries (`LOOPER_PRESS` in `inst`, `vel` the step, length 1, after their note), played as `LEV_PRESS`. Measured: +6.0 dB at 3 steps, back to 0.0 dB, +0.9 dB after 10 ms and +5.8 dB after 100 ms, the release from +6 dB, a keys chord +4.0 dB at 2 steps, the loop +6.0 dB. All host checks of both firmwares pass; `looper` 50,204 bytes (+1,388), `loop` 50,976 |
| M4 | Test 1, `loop` on the Orba (100 s, lead, 39 strikes, an overdub; `build/device/log_60_prd0014_m4_test1.csv`): `isr_max_cycles` 91,652 of 115,200 (F8 passed), no fault, `audio_err` 0. 20 held notes reached a press step (most of them 3; first step 360–960 ms after the touch began, some went up and down several times); 3 held notes of 1.2–1.9 s stayed at step 0; in the overdub 2 notes reached step 2. Frederik: "It felt actually very nice." Two changes: a lighter finger should make a note quieter, and only the lead should take a press |
| M3 | After test 1: the rest is fixed (the mean from 300 to 400 ms), 3 steps down (−2 dB each) that count after 100 ms (tried on the 45 touches of M1 run 2 and test 1: no quieter note at the lift in run 2, 2 of 18 in test 1, both slow lifts; 3 touches of test 1 got lighter in the middle, one for 1 s); a press entry keeps its step as a signed byte (a bank of test 1 plays as before); only lead notes take a press (`loop.c`, `voices.c`), a press entry of another instrument does not load. Measured: +6.0 dB up, −6.0 dB down, 0.0 dB back, a keys note unchanged. All host checks of both firmwares pass, the handpan images unchanged; `looper` 50,132 bytes |
| M4 | Test 2, `loop` (77 s, only the lead, 56 strikes; `build/device/log_60_prd0014_m4_test2.csv`): no fault, `audio_err` 0. Of 22 held notes 15 reached step 3 and 5 step −3; most presses went from 0 to 3 within 40–80 ms; many of them were soft strikes. Frederik: "it's not bad", but at +6 dB a soft note barely changes when pressed: from any strike a press should reach full volume, and a light finger almost silence |
| M3 | After test 2: the steps as thirds of the way to a full press and to a light finger (F2); the level from the strike to full and to −36 dB under full (F3), from the level the voice holds (an 8-bit voice rounds the held step of a soft note: from strength 0.1, 1 of 15 in place of 1.47) with a cube root by Newton's method. Test 2's touches replayed: the steps climb 1, 2, 3 in place of jumping; the full presses still reach 3. Measured: struck at 0.6, +6.6 dB to full, −29.4 dB to −36 dB under full; a soft note (0.1) pressed as loud as a hard one, a hard one unchanged. All host checks of both firmwares pass, the handpan images unchanged; `looper` 50,368 bytes |
| M4 | Test 3, `loop` (167 s, the lead over a playing loop, 322 strikes; `build/device/log_60_prd0014_m4_test3.csv`): `isr_max_cycles` 94,134 of 115,200, no fault, `audio_err` 0. Frederik: "it feels quite nice and gives a new level of expressiveness"; twice a note felt choked. The log: 8 of 22 held notes went to step −1, all after a hard strike (strength 104–127, rest 643–777): the finger relaxed, the sum fell 18–30 % 0.3–1.3 s after the rest was taken, 3 of them 20–320 ms before the lift. From a hard strike step −1 is −12 dB: the choke. Frederik: aftertouch only in lofi, the 8-bit lead without it |
| M3 | After test 3: the way down starts 25 % under the rest (replayed on the 4 logs: no step down in tests 1 and 3, 4 of the 5 lighter fingers of test 2 still go down; at 30 % only 3 of 5); the press only on lofi lead notes (`loop.c`), so the 8-bit rounding of the held level is gone from `voices.c`; `render_looper` checks the press in the lofi world only. All host checks of both firmwares pass, the handpan images unchanged; `looper` 50,408 bytes |
| M4 | Test 4, `loop` on the Orba: Frederik: "perfect. I think that was it." Status not read. **Done** |

## Decision records

- Open questions 1–3: the PRD's proposals (the loop records the press at 16ths; bass, keys and lead; level
  only). Claude took them when Frederik asked for the build; he did not object. After test 1 Frederik answered
  question 2: lead only.
- Quieter (Frederik after test 1): a finger lighter than its rest makes the note quieter, down to −6 dB;
  Claude's design: the rest fixed after 400 ms, a step down counts after 100 ms (the lift).
- The range (Frederik after test 2, Claude's proposal): from any strike, full volume at a full press and
  −36 dB under full at a light finger, 3 steps each way. Claude's addition from the log: the steps as thirds of the
  way in contact area (to a sum of 720 and 220), not in % of the rest.
- After test 3: lofi only (Frederik). The choke: a dead zone of 25 % under the rest (Claude, from the
  log).
- The saved bank: version 4 (`LOO4`) only when a press entry is in it; else version 3, so a `looper` from
  before this PRD (the branches of looper PRD 0011 and 0012) still reads it. A `looper` from before refuses a version
  4 bank and starts empty: flash an older `looper.bin` only after a bank with no press, or lose the 8 patterns.
- The press in `firmware/shared/touch.c`, not in a looper file: it is a touch feature of the same signals;
  the handpan does not call it, and its images do not change.

## Open questions

All answered: 1 yes, at 16ths; 2 only the lofi lead; 3 level only; 4 enough range with the sum
of the 3 sensors (M1 run 2).


1. **Does the loop record the press?** Proposal: yes, at 16ths (F6), so the loop plays what you heard. It costs one
   entry a step change, from the 2,000 notes of a layer, and a new saved version. The cheaper choice: live only, the
   loop plays the strike's level.
2. Bass too, or only keys and lead? The bass notes are often short. Proposal: all three, the same code. **Answered
   after test 1 (Frederik): only the lead.**
3. Level only, or the tone too (the lofi low-pass opens as at a harder strike)? Proposal: level only, then by ear.
4. Is there enough range? If M1 shows a press only 1–2 steps over the noise, a swell of 2 levels may not feel worth it.
