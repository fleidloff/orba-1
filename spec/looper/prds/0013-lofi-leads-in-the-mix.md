# Looper PRD 0013: Lofi leads that come through the mix

- Status: done, checked by Frederik on the Orba, on `feat/looper-prd-0013-lofi-leads`
- Owner: Frederik
- Changes: [looper PRD 0007](0007-lofi-mode.md) (the tape wobble on all lofi voices),
  [looper PRD 0009](0009-rework-the-instruments.md) (the lofi lead sounds, their levels)
- Touches: `firmware/looper/voices.c/h` (the `lofi_lead` table, the wobble, two voices for a struck lead, the keys voice),
  `firmware/looper/chip.c/h` (a steady voice, the FM index by strength, a resonator at a new pitch), `tools/render_looper.c`
  (the leads in a lofi song, the audition round, the checks), `spec/looper/docs/architecture.md`, `firmware/looper/CLAUDE.md`

## Problem

Frederik played the 8 lofi leads on the Orba, over lofi loops. In PRD 0009 they sounded fine on the Mac, alone. On the
Orba, in the mix, they do not.

| Pad | Sound | Frederik | What the code does today |
| --- | --- | --- | --- |
| 1 | soft flute | too much breath; the slow attack makes it hard to play in time | sine, breath 0.09, rise 4 ms a step: full level after 56 ms; vibrato ±10 cents after 300 ms |
| 2 | muted trumpet | a bit out of tune (the wobble?), too far from a real trumpet; wants an open trumpet or a flugelhorn | FM ratio 1, index 0.5, low-pass 3 kHz, rise 56 ms; vibrato ±2.6 cents |
| 3 | whistle | slow attack as pad 1; does not cut through the mix | sine an octave up, rise 5 ms a step: full level after 70 ms; vibrato ±17 cents at 6 Hz after 150 ms |
| 4 | Rhodes lead | only the wobble makes it sound odd | FM, tremolo 0.3 at 4 Hz, no vibrato |
| 5 | handpan | the first sound that fits for volume | modal, struck |
| 6 | nylon pluck | good as is | modal, struck |
| 7 | soft synth | volume fine; too much wobble and vibrato | pulse, low-pass 1.1 kHz, vibrato ±8.6 cents after 350 ms |
| 8 | music box | not bad at all, fun to play | modal, struck |

Facts:

- The tape wobble moves all lofi voices ±10 cents at 0.5 Hz (PRD 0007). Only the plucked bass keeps its pitch. On a
  held lead note the wobble adds to the vibrato: on the whistle up to ±27 cents.
- The struck sounds (5, 6, 8) are short. The wobble has no time to show on them. The held sounds (1, 2, 3, 4, 7) show it.
- With the 3 dB volume steps, a rise starts at −42 dB. On pads 1 and 3 the note stays under −20 dB for its first
  30–40 ms. That is late for a lead.
- PRD 0009 set the lead levels by A-weighted rms of each lead alone. The lofi keys play up to D5, in the same octave as
  the lead (D4 and up). Alone, a lead is loud enough. Over the keys, a pure sine is masked.
- A Mac check that passes is not a check on the Orba (PRD 0007, the load; now the mix).

## Goal

1. Each lofi lead comes through a lofi loop on the Orba, as pad 5 (handpan) does today.
2. A note starts when the finger strikes, also on the soft sounds.
3. The held leads sound in tune: no audible drift of the tape on a lead note.
4. Pad 2 sounds like an open trumpet or a flugelhorn.

## Users

| User | Wants |
| --- | --- |
| Frederik | to play a lead line over his lofi loops and hear it, in time and in tune |

## User stories

1. I play a lead line with pad 1 over a lofi loop with keys, bass and drums. I hear each note when I strike it, and
   the line is clear over the keys.
2. I hold a long note on pad 3 or 7. It stays in tune with the keys. A small vibrato comes in late, as a player's.
3. I play pad 2. It sounds like a flugelhorn or an open trumpet, not like a muted one.
4. I play pads 5, 6 and 8. They sound as before.

## Scope

### In scope

- Pads 1, 2, 3, 4 and 7 of the lofi lead: attack, breath, vibrato, wobble, level, and the timbre of pad 2.
- The checks in context: each lead over a lofi song, on the listening page and on the Orba.

### Out of scope

- Pads 5, 6 and 8 (Frederik: fine). They change only if a change of the wobble for all voices touches them.
- The 8-bit leads.
- Aftertouch (a press that changes a held note): [looper PRD 0014](0014-aftertouch.md).
- The tape wobble of keys and bass, unless the leads need it (F4).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | Pads 1 and 3 reach their full level in 15 ms or less (proposal: rise 1 ms a step), so a note sounds at the strike. |
| F2 | Pad 1 has less breath (proposal: a third of today). If a breath stays, it is loudest at the onset (a chiff), not over the whole note. |
| F3 | Pad 2 reaches full level in 15 ms or less too, unless a candidate on the page needs a slower swell and Frederik picks it. |
| F4 | The held lofi leads (1, 2, 3, 4, 7) do not follow the tape wobble, as the plucked bass. If they then beat against the wobbling keys by ear, the wobble of all voices goes down to ±5 cents in place of this. |
| F5 | The vibrato of pads 1, 2, 3 and 7 is at most ±5 cents and starts after 400 ms or later. Pad 4 keeps its tremolo and has no vibrato. |
| F6 | Pad 2 becomes an open trumpet or a flugelhorn: brighter at a hard strike, a short scoop up into the pitch at the onset (proposal: from −30 cents in 30 ms), round and darker at a soft strike. The name in `render_looper.c` changes with it. |
| F7 | The level of each held lead (1, 2, 3, 4, 7) in the lofi song is set against pad 5, the reference: the same loudness by ear on the page, then on the Orba. A host check keeps each held lead within 1 dB(A) of the level picked. |
| F8 | `render_looper` writes a new audition round with, for each lead: today's sound and the candidates, each alone and over a lofi song of keys, bass and drums (pattern 5 style), at the same volume as on the Orba. |
| F9 | The audio load of the busiest lofi case stays under the limit of PRD 0007 (115,200 cycles), measured on the Orba. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F8: the round with today's leads in context, plus 2–3 candidates for each of pads 1, 2, 3, 4 and 7 | Frederik listens on the page, picks one per pad or asks for another round |
| M2 | F1–F7 with the picks of M1 | the 3 host checks, `make -C firmware/looper`, `make -C firmware/handpan` unchanged |
| M3 | Frederik plays `loop` on the Orba: the leads over a lofi loop (checklist below) | by hand; the load from the status (F9) |

### Test on the Orba (M3)

1. Pattern 5, keys, bass and a groove in the loop.
2. Lead pads 1, 2, 3, 4 and 7, a fast line and a long note each: is each note there at the strike? In tune? Through the mix?
3. Pads 5, 6 and 8, a fast line: every note as loud as the one before? The note before fades fast: too short?
4. Keys 3 or 4 (felt piano, celesta), a held chord tilted fast: any click?
5. Read the status before you flash your daily firmware (the load: a struck lead now rings out on a second voice).

## How it works (M1)

- `render_looper N leads` writes round N with only the lofi leads: for pads 1, 2, 3, 4 and 7 today's sound and its
  candidates, each alone and over a lofi song (groove 1, the Rhodes chords I vi IV V voice-led, the picked electric
  bass, a lead line of 8ths, 16ths and long notes; 4 bars at 100 BPM). Pads 5, 6 and 8 in the song as the reference.
  A candidate has today's level (the loudest 400 ms of the phrase), then the dB its label says.
- Pads 4 and 7 also have today's sound with all voices at ±5 cents of wobble (the other way of F4).
- The candidates are in `tools/render_looper.c` (`cands`). Round 4 is the first; the feedback goes to
  `spec/looper/prds/0009-feedback.json` with the round, as in PRD 0009.
- `chip.c/h`: `steady` (a voice skips the wobble and keeps the dip of a knock: `chip_dip`) and `soft_index` (the FM
  index rises with the strength). `voices_audition_wobble` sets the wobble on the host only.

- M2: the picks are in `lofi_lead` (`voices.c`) at the gains of round 4; the wobble of all voices is ±6 cents
  (`WOBBLE` 0.0035). `render_looper` checks: the held leads within 1 dB(A) of the levels picked (F7), a steady voice
  keeps its pitch and still dips, the held leads steady with a vibrato of 5 cents at most after 400 ms (F4, F5), pads
  1, 2, 3 at 90 % of their level within 20 ms (F1, F3), the wobble about ±6 cents. The old check "the 8 lofi leads
  within 2 dB(A)" is gone: each lead has its own picked level now.
- The fix of open question 4 (Frederik: "fix it first"): a resonator stops its ring when it starts at another pitch
  (`chip_start`); a struck lofi lead note (5, 6, 8) takes the other voice (`echo`, free in lofi) and the note before
  rings out fast (`RING_OUT_MS`, 15 ms a 3 dB step: −30 dB in 150 ms); a new keys note takes the quietest busy voice,
  not the oldest. Measured: F#4 150–450 ms after D4 within 0.1 dB of a clean strike (was −39 to −21 dB); the cut of a
  ring two notes back is 21 dB under the peak at 100 ms a note, 35 dB at 150 ms (a ring-out of 30 or 50 ms a step left
  13 and 10 dB at 100 ms); a held keys chord swept through the tilts (felt piano, celesta) has no larger sample steps
  than on `main`. In the phrase pads 5, 6, 8 are now −30.2, −30.5, −34.8 dB(A) (clean strikes; their gains are
  unchanged). `render_looper` checks the level over a ringing note.
- Measured: pads 1, 2, 3 reach 90 % of their level after 16, 18 and 19 ms (before: 50–65 ms). The rise of 1 ms a
  step is 14 ms; the 1 ms smoothing of the level and the low-pass add the rest. F1 and F3 hold by ear (Frederik's
  picks); the check is 20 ms.

- M3, test 1 with `loop`: Frederik played 3.4 min (257 lead strikes, 7 keys, 6 bass); "all fine" on
  every point of the checklist. Status: `isr_max_cycles` 93,224 of 115,200 (F9), no crash, no audio error. The log
  was read by Frederik (`build/device/log_60.csv`); a second read failed, the Orba had left DFU.

## Decision records

Taken with Frederik, round 4 on the listening page:

- **Pad 1: candidate B**, a little FM (2nd and 3rd harmonic), a fast attack, a third of the breath, a small late
  vibrato, steady, at today's level. Not +3 dB (C dropped).
- **Pad 2: candidate B, an open trumpet**: bright, fast, a scoop from −35 cents in 20 ms, brighter when hard
  (`soft_index`), steady. The flugelhorn (A) dropped. The name is "open trumpet".
- **Pad 3: candidate B**, the whistle with a fast attack and a small late vibrato, steady, 3 dB louder.
- **Pads 4 and 7: candidate A**, steady (no tape wobble); pad 7 with a small late vibrato. Its attack stays.
- **The wobble of all voices: ±6 cents** (was ±10). Frederik dropped the ±5 cents of the samples, but asked for less
  wobble than ±10: "maybe ±6 cents".
- **Pads 5, 6, 8 stay** (kept in the song).
- **A struck note over a ringing one keeps its level** (open question 4, "fix it first"): two voices for the struck
  lofi leads, a ring-out of 15 ms a step for the note before (the cleanest of 15, 30, 50 ms), the quietest keys voice
  for a new note. On a real handpan the note before rings on longer; here it fades in about 150 ms.

- **Check the leads in context, then on the Orba.** The leads alone passed PRD 0009 on the Mac and failed in the mix
  on the Orba. The listening page of PRD 0009 (`tools/audition.py`) is reused: no new page, a new round with the song
  under each lead.

## Open questions

1. Aftertouch: a PRD of its own (Frederik), [looper PRD 0014](0014-aftertouch.md).
2. Headphones or the speaker in the test? The speaker loses the low notes (experiment PRD 0009). If it was
   the speaker, the round of F8 also gets a speaker version of each sample (a high-pass as there).
3. F4: do the leads out of the wobble beat against the keys? Answered: steady leads, and less wobble for all (±6
   cents).
4. **A struck note over a ringing one (found in M2, fixed, see M2 and the decision records).** The lead is one voice. A new note keeps the ringing
   of the note before and retunes it to the new pitch, so the old ring and the new strike add or cancel. On pads 5, 6
   and 8 an F#4 struck 150–450 ms after a D4 is −39 to −21 dB, by the timing alone; on a silent voice −27.5 dB (the
   handpan). The lofi keys share it when a chord takes the oldest voice. A fix: the new note on a clean voice (the
   lead's second voice, `echo`, is free in lofi), the old one rings out. A change of how 5, 6 and 8 feel: Frederik
   decides.
