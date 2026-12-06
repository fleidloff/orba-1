# PRD 0005: Band variations

- Status: done, checked by Frederik on the Orba
- Owner: Frederik
- From: [PRD 0003](0003-handpan-with-9-notes.md), Out of scope: "Drum variations (fills, changes from bar to bar): a
  later PRD" (Frederik, M7)
- Changes: the drums and the bass of [PRD 0003](0003-handpan-with-9-notes.md) (Drums: 8 patterns; Bass: it follows
  what you play)
- Touches: `firmware/handpan/drums.c` (also: the rim tap replaces the clave), `firmware/handpan/bass.c`, `tools/render_drums.c`, `spec/handpan/docs/architecture.md`

## Problem

The drums play the same bar again and again. Each hit of a voice has the same level, and each hit is exactly on the
grid. After a few bars the band sounds like a machine.

The bass is better: its strength changes within 8 % on each note, and its patterns are two bars long. But it is
exactly on the grid too, and it repeats every two bars.

## Goal

1. The band sounds like a person who plays along: no two bars are exactly the same.
2. The band stays calm under the handpan. A variation never makes the band busier than the pattern you picked.

## Users

| User | Wants |
| --- | --- |
| Frederik | a band that sounds natural for a long jam, but never busy under a busy handpan |

## User stories

1. I play along with drum pattern 4 for some minutes. No two hits sound exactly the same, and the groove stays the
   same.
2. I listen to bar 1 and bar 2. They are a little different, but I hear the same pattern.
3. At the end of each 8 bars, a short fill tells me that a new phrase starts.
4. I pick pattern 1 or 2. It stays sparse: no ghost notes, and the fill is small.
5. I use the metronome (the wood click) or the tempo preview. It stays exact: no variation.

## Scope

### In scope

1. Small changes on each hit: level and timing, for the drums and the bass.
2. Ghost notes: very quiet extra drum taps, only in the denser patterns.
3. A and B bars: each drum pattern gets a second bar that is a little different; the bass gets a small change every
   second time through its two bars.
4. Fills: one short drum fill at the end of each 8 bars.

### Out of scope

- The band follows how much you play (density). Frederik: no busy drums under a busy handpan.
- Bass approach notes (a note that leads into the next root). The bass cannot know a root change before it comes:
  the root changes only after you play a note on beat 1 or 3. And we stay in one scale.
- A switch for the variations. They are always on, except for the metronome and the tempo preview.
- New drum voices.

## How it works

### The phrase

- The band counts 8 bars from the band start (the lift of the tap that turns the drums or the bass on while both are
  off, [PRD 0009](0009-pad-layout-without-play.md); before it, the tap on pad 5). After bar 8 it starts
  at bar 1 again.
- A pattern change (drum menu or bass menu) keeps the position in the phrase. No restart.
- The drums play this order (Frederik): A B A B A B A F. A is the pattern of today. B is the second bar. F is bar A
  with the fill on beat 4.

### 1. Small changes on each hit

- **Level:** each drum hit gets a random change of ±1.5 dB (proposal). The bass keeps its change of 8 % in strength.
- **Timing:** each drum hit and each bass note starts 0 to 4 ms late (proposal), a new random value for each hit.
  Only late: the clock fires on the step, and a hit cannot start before its step. A fixed 4 ms delay of the whole band
  does not matter, because you play along with the band and not the reverse.
- The cajon bass on beat 1 stays a little closer to the grid (0 to 2 ms, proposal). It is the anchor of the groove.

### 2. Ghost notes

- A ghost note is a very quiet tap of the cajon slap or the hand drum, about 18 dB below a normal hit (proposal).
- Only in patterns 4 to 8. Patterns 1 to 3 stay sparse.
- Each pattern has a short list of sixteenths where a ghost note can sound (never on a step with a hit). On each of
  these steps, a ghost note sounds with a chance of 25 % (proposal). At most 2 ghost notes in one bar.

### 3. A and B bars

- **Drums:** each pattern gets a B bar. The B bar changes one or two hits of the A bar: a hit moves by one
  sixteenth, a slap becomes a hand drum tone, or one hit is added or left out. You hear the same pattern.
- **Bass:** its patterns are already two bars long. Every second time through (bars 3–4 and 7–8 of the phrase), one
  note changes to another note of the same chord: root to octave, or fifth to octave (proposal). The bass needs no
  new knowledge about the chord: the root, the fifth and the octave come from the root it follows today.
- Proposals for each B bar are set by ear in M2, as in PRD 0003.

### 4. Fills

- The fill is on beat 4 of bar 8 (4 sixteenths). It replaces the hits of beat 4 of that bar.
- The fill matches the pattern: a small fill for a sparse pattern (pattern 1: one rim pickup; pattern 2: a cajon
  bass and a rim tap), a fuller fill for a dense pattern (hand drum tones in sixteenths). At most one hit on each
  sixteenth.
- The bass rests under the fill (Frederik): it leaves out each note on beat 4 of bar 8, so the fill is heard.
- The band level of PRD 0003 (it follows how loud you play) applies to all hits: the ghost notes and the fills too.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Each drum hit and each bass note gets a random change in level and a random delay of 0 to 4 ms, as in [Small changes](#1-small-changes-on-each-hit). |
| F2 | Patterns 4 to 8 have ghost notes, as in [Ghost notes](#2-ghost-notes). Patterns 1 to 3 have none. |
| F3 | Each drum pattern has a B bar, and the bass changes one note every second time through, as in [A and B bars](#3-a-and-b-bars). |
| F4 | A fill on beat 4 of bar 8, and the bass rests there, as in [Fills](#4-fills). |
| F5 | The metronome and the tempo preview (pattern 0) have no variation. |
| F6 | The block size does not change the sound (the check of PRD 0003 stays). The random values come from the noise of each voice, with a fixed seed, so the host check is the same on each run. |
| F7 | No new voice. The audio interrupt stays inside its limit of PRD 0003. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1 and F5 on the Mac: `render_drums` renders the band with the small changes, as WAVs | the host checks pass (timing 0–4 ms late, level within ±1.5 dB, pattern 0 exact, the block size check); Frederik hears a more natural band |
| M2 | F2 and F3 on the Mac: ghost notes and the B bars, 8 bars of each pattern as WAVs | the host checks pass (no ghost notes in patterns 1–3, at most 2 in a bar); Frederik likes each B bar |
| M3 | F4 on the Mac: the fills, 16 bars of each pattern as WAVs | the host checks pass (the fill only in bar 8, beat 4; no bass note there); Frederik likes each fill |
| M4 | All on the Orba (F6, F7) | Frederik plays along with each pattern; `isr_max_cycles` inside the limit of PRD 0003 |
| M5 | Frederik checks it | by hand |

## Decision records

Taken with Frederik:

- **Only the four variations: small changes, ghost notes, A and B bars, fills.** The band does not follow how much
  you play: busy drums under a busy handpan are too much.
- **No bass approach notes.** The bass learns a new root only after you play it on beat 1 or 3. It cannot lead into
  a root change, and we stay in one scale.
- **The phrase is A B A B A B A F.** The drums change from bar to bar, and the fill ends each 8 bars. It replaces
  A A A B A A A F (fewer changes).
- **The bass rests under the fill.** It leaves out each note on beat 4 of bar 8, so the fill is heard. The other
  choice was that the bass plays through.

- **The rim tap of the frame drum replaces the clave**. The clave rang at one pitch (2480 Hz, 45 ms)
  and sounded like a high handpan note. Frederik compared it with a rim tap and a dry clave, at the same loudness,
  and picked the rim tap, 2 dB softer, then 1 more dB softer (0.25).
- **The ambience 4 dB softer** (Frederik: "still very loud compared to the rest"). Not part of the band,
  but changed on this branch.

Taken by Claude while building, for Frederik's review:

- **A ghost note avoids every hit except the shaker.** The shaker plays each sixteenth in patterns 6 and 8, so "never
  on a step with a hit" cannot include it.
- **The fill replaces all hits of beat 4, the shaker too.**
- **The bass rests only when the drums play a fill.** With the drums off, there is no fill, and the bass plays
  through.
- **The bass note that changes is never on beat 4 of bar 8**, so the change is heard in bars 7-8 too.
- **The drum and bass proposals** (B bars, ghost steps, fills, the bass note that changes) are in `firmware/handpan/drums.c`
  and `firmware/handpan/bass.c`, next to the patterns.

## Test session

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/play.bin` (Vol+ held at power-on for DFU). The image ends
in DFU (both volume buttons held 2 s), then `python3 tools/read_status.py` prints the status block. At the end, flash
`orba` back ([hardware.md, Development loop](../../hardware/hardware.md#development-loop)).

This branch starts from `main`: the image does not have the menu toggles of PRD 0006 (the tap that opens a menu only
opens it).

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `play` (M4, the band varies) | M4, F1–F7 | On USB, speaker. Bass on (any pattern), drums pattern 1, start the band (hold "A", tap pad 5). Play along for at least one phrase (8 bars, about 21 s at 90 BPM), then go to the next pattern, up to 8. Listen: no two bars sound the same; a fill at the end of each 8 bars, and the bass rests under it; patterns 1–3 stay sparse (no ghost notes); the rim tap level in patterns 1, 2 and 8. Change the pattern in the middle of a phrase: no restart, the fill still comes at bar 8. Stop the band, hold "A", tap pad 7: the tempo preview click stays exact. Then the busy case for a minute: drums 8, bass 8, an ambience, the room, many notes and chords. End with both volume buttons | `isr_max_cycles` at most 115,200 (40 %, ADR 0007); `debug[19]` and `debug[24]` (drums and bass) near the 12.7–12.9 % of PRD 0003 test 21; `debug[1]` under 10 ms; no errors. Frederik: the band sounds like the WAVs on the Mac; the rim tap level fits **Done, by ear.** Frederik: the rim tap a little too loud, the ambience still very loud next to the rest; both lowered (rim −1 dB, ambience −4 dB), then "it's perfect". Status block of a second run with the new levels (48 s, 78 touches, ended with the buttons): no errors; touch-to-sound 4.0 ms average, 5.5 ms at most; `isr_max_cycles` 88,494 (30.7 %, under the 40 % of ADR 0007). The slowest block: drums and bass 10.7 %, ambience 5.4 %, handpan 5.4 %, room 8.3 %, limiter 0.8 %; each at most 13.7 %, 9.9 %, 6.8 %, 8.7 %, 0.9 %. Drums and bass on their own: 13.7 %, was 12.9 % in PRD 0003 test 21, so the variations cost about 1 % |

## Open questions

1. The amounts (±1.5 dB, 0–4 ms, −18 dB, 25 %) are proposals. Set by ear in M1 and M2.
