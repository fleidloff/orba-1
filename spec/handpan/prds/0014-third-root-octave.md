# PRD 0014: A third octave for the root

- Status: done, checked by Frederik on the Orba, on `feat/prd-0014-third-root-octave`
- Owner: Frederik
- Changes: [PRD 0003](0003-handpan-with-9-notes.md): the root range (±12 semitones) in the pad table, in
  [Dial steps](0003-handpan-with-9-notes.md#dial-steps) and in the root gauge of M6; the tap on pad 6 (+1 semitone
  today)
- Touches: `firmware/handpan/controls.c` (range, tap, dial, load), `firmware/handpan/controls.h` (the header comment),
  `firmware/handpan/play.c` (`root_gauge`), `firmware/handpan/handpan.c` (partials above the audio band), `tools/test_controls.c`,
  `tools/render_handpan.c`, PRD 0003

## Problem

The root (pad 6 in setup mode) moves the handpan from −12 to +12 semitones around D3. That is two octaves: the Ding
from D2 to D4. A tap on pad 6 with "A" held moves the root one semitone, so a jump of an octave takes 12 taps. The
ring shows the root as a gauge: down from D in blue, up from D in orange, 1.5 semitones an LED, D = pad 1 white.

Frederik wants one more octave to play higher, and a fast way to change the octave.

## Goal

1. The Ding goes from D2 to D5: three full octaves, with D as the anchor.
2. A tap on pad 6 changes the octave; the dial changes the semitone.
3. The root gauge shows each octave in its own color (blue, orange, magenta) and each D in white.

## Users

| User | Wants |
| --- | --- |
| Frederik | a higher, brighter handpan, a fast octave change, and to see at a glance in which octave the root is |

## User stories

1. I hold "A" and tap pad 6. The root menu opens and the gauge shows the root. Nothing else changes.
2. I hold "A" and tap pad 6 again. The root goes up one octave, the note stays the same: E2, E3, E4, then back to
   E2. D goes D2, D3, D4, D5, then back to D2.
3. I release "A" and turn my finger clockwise. The root goes up one semitone a step, up to D5, and down to D2 the
   other way.
4. The gauge: at D3 the ring is full blue and pad 1 is white. One step up, orange starts to fill the ring from pad 1.
   At D4 the ring is full orange and pad 1 is white; above it magenta fills the ring.
5. The band plays while I move the root to the top octave. The bass and the drone stay in their low range and follow
   the new root, as today.

## Scope

### In scope

- The root range D2 to D5 (−12 to +24 semitones from D3), for the tap, the dial and the saved settings.
- The tap on pad 6: the first tap opens the root menu (as today), the next taps go up one octave.
- The new root gauge: one color an octave, white on each D.
- The handpan stays clean at the top: no partial above the audio band.

### Out of scope

- A root below D2: the bass and the drones fold every root into D2..C#3, so a lower Ding would put them above it.
- The default root: it stays D3 (0). Its gauge changes from one white LED to a full blue ring with pad 1 white.
- The dial step size: one semitone a step, as today.
- The setup overview: pad 6 stays dim white at D3 and bright white for any other root (Frederik).
- The bass and the drones: they fold the root into D2..C#3 today (`bass.c`, `ambience.c`) and keep doing so. The
  Ding is never below D2, so they are never above the Ding.
- The note vibration: it depends on the distance to the Ding, not on the pitch, so it does not change.
- The saved layout: the root is an `int8_t`, −12..+24 fits; no new version.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | The root goes from −12 (D2) to +24 (D5) semitones from D3. The dial moves it one semitone a step and stops at D2 and at D5. |
| F2 | The first tap on pad 6 with "A" held opens the root menu and changes nothing (as today). Each next tap moves the root up one octave (+12); when that goes above D5, the root goes to the lowest octave of the same note (D5 → D2, C#5 → C#3, E4 → E2). Each tap plays the soft Ding, as today. |
| F3 | Saved settings load the root clamped to −12..+24. A root saved by an older image (−12..+12) loads unchanged. |
| F4 | The root gauge counts n semitones above D2 (0..36): the octave is n / 12, the step in it is n % 12. The octave colors are blue (D2–C#3), orange (D3–C#4), magenta (D4–C#5). From D3 up, the ring below is full in the color of the octave below. The color of the octave fills the ring from pad 1, clockwise, 1.5 semitones an LED (8 LEDs = one octave). On a D (n % 12 = 0), pad 1 is white: D2 = pad 1 white alone, D3 = white on a full blue ring, D4 = white on a full orange ring, D5 = white on a full magenta ring. |
| F5 | The magenta looks clearly different from the orange and from the blue on the Orba LEDs. Frederik checks it by eye. |
| F6 | No handpan partial sounds at or above 20 kHz, for all 8 sounds and all 8 scales; such a partial is silent. At 48 kHz a partial above 24 kHz folds back as a false tone: the kalimba (17.55 × the fundamental) reaches 41 kHz at the top note of D5 (In and Akebono, D7). Below that it changes only partials nobody hears: today the kalimba reaches 20.6 kHz at D4 in In and Akebono; the marimba (10 ×) reaches 23.5 kHz at D5. |
| F7 | The gauge colors are portable logic with a host check in `tools/test_controls.c` (like `controls_menu_light`): the check fails if F4 breaks. `tools/test_controls.c` also checks F1–F3; `tools/render_handpan.c` checks F6 and renders the top octave (D4 to D5) of each sound. |
| F8 | PRD 0003 says ±12 and +1 a tap in the places listed under "Changes". They are updated to point to this PRD. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1–F4, F6 as failing checks in `tools/test_controls.c` and `tools/render_handpan.c` | they fail on `main` |
| M2 | F1–F8 | the project's checks pass; `make -C firmware/handpan` builds |
| M3 | Frederik listens to the top octave of the 8 sounds on the Mac | WAVs in `build/host/handpan/` |
| M4 | Frederik checks it on the Orba | by hand, see Test session |

## Decision records

Taken with Frederik:

- **The Ding goes from D2 to D5.** Three full octaves, anchored on D: the scales are in D, the default root is D3,
  and the setup overview marks D3. Not chosen: C2 to C5. The bass and the drones fold every root into
  D2..C#3, so a Ding of C2 or C#2 would put them an octave above the Ding. Not chosen: a Ding at D1 (37 Hz), the
  speaker cannot play it.
- **A tap changes the octave, the dial the semitone.** The first tap only opens the menu. A jump of an octave is one
  tap, not 12. The wrap goes to the lowest octave of the same note, so the note name stays.
- **One color an octave, white on each D.** Each octave fills on top of the full ring of the octave below, so the
  four Ds differ by the color under the white pad 1. The octave colors do not follow the usual octave numbers (they
  change at C); on the ring this does not show.
- **Magenta for the third octave.** It is far from the blue and the orange of the gauge, and no other root display
  uses it. Not chosen: green (it means "on" for drums, bass and the battery), red (it means "off" in setup mode, and
  it is close to orange).
- **The setup overview stays white on pad 6.** The octave shows when you open the root. No side change.

## Open questions

1. The magenta (proposal: 255, 0, 200) and its brightness next to the orange: set by eye in M4. **Closed
  :** 255, 0, 200 stays (Frederik: "the colors are nice").
2. Does the top octave sound good on all 8 sounds? High notes ring short (the decay falls with the pitch). If one
   sound is too thin or too short up there, Frederik decides in M3: keep it, or change that sound's decay at the top. **Closed:** all 8 stay as they are (Frederik: "notes sound good across all registers").

## Test session

Flash with `dfu-util -a 0 -s 0x08000000:leave -D build/fw/orba.bin` (Vol+ held at power-on for DFU).

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `orba` | M4 | On the speaker. Hold "A", tap pad 6: the gauge opens, the root does not change. Tap pad 6 again: the root goes up one octave a tap and wraps to the lowest octave of the same note. Release "A", turn to D2: pad 1 white alone; the dial stops there. Turn clockwise: blue fills, D3 = white on full blue, orange fills, D4 = white on full orange, magenta fills, D5 = white on full magenta; the dial stops there. Play all 9 notes at D5 with a few sounds (pad 4). Start the band, move the root up to D5: the bass and the drone follow | Is the magenta clearly its own color? Can you tell the four Ds apart? Does the top octave sound clean (no false tones), and do you like it? **Done.** Frederik: "it's perfect. Notes sound good across all registers and the colors are nice". M3 (the WAVs) passed too. |
