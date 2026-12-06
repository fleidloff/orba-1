# PRD 0017: A ready flash when "A" is held

- Status: done, checked by Frederik on the Orba ("it's perfect. much faster navigation for me"), on
  `feat/prd-0017-ready-flash`
- Owner: Frederik
- Changes: [PRD 0013](0013-chord-with-a.md) (the 400 ms before a pad opens setup now shows)
- Touches: `firmware/handpan/controls.c`, `firmware/handpan/controls.h`, `firmware/handpan/play.c` (the lights), `tools/test_controls.c`

## Problem

A pad opens setup mode only when "A" was held for 400 ms (PRD 0013). Then the Ding is damped. Nothing else shows it.
The damp is hard to hear when the room sound or the band plays. You cannot know when you can tap the pad.

## Goal

1. When only "A" is held for 400 ms, all 8 LEDs flash white, softly, one time. Then I know: the next pad tap opens its
   menu.

## Users

| User | Wants |
| --- | --- |
| Frederik | to see when the hold on "A" is long enough to open a menu |

## User stories

1. I hold "A" alone. After 400 ms all 8 LEDs flash white softly, then show the play glow again. I tap pad 1. The drum
   menu opens.
2. I strike "A" and lift it within 400 ms. No flash.
3. I strike "A" and pad 3 together and keep both fingers on. No flash.
4. I hold "A" and press Vol+. The vibration changes as before. No flash.
5. I hold "A" for 2 s. The flash comes one time, at 400 ms, not again.

## Scope

### In scope

- The flash: when it comes, and how it looks.

### Out of scope

- The 400 ms (`DAMP_MS` in `firmware/shared/touch.c`), when setup mode opens (PRD 0013), the setup lights.
- A haptic tick at 400 ms. Built only if the flash is not enough (open question 2).

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | When the touch on "A" is damped (`TOUCH_DAMP`, 400 ms) and at that time no pad 1..8 is touched, no volume button is pressed and setup mode is not open, the 8 LEDs flash. |
| F2 | The flash: all 8 LEDs white, soft (a peak of about 25 % white over the play glow), fast in and out over about 250 ms, one time per touch on "A". Then the lights are as before. Values tuned on the Orba in M3. |
| F3 | No flash in any other case: "A" lifted before 400 ms, a pad or a volume button with "A", an open setup mode, the touch on "A" that closed a setting (setup is ready at once, PRD 0013). |
| F4 | The battery gauge, the volume gauge and the low-battery LED on pad 8 stay over the flash, as they stay over the play glow today. |
| F5 | `tools/test_controls.c` checks F1 and F3, and fails when they break. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | F1, F3 as failing checks in `tools/test_controls.c` | they fail on `main` |
| M2 | F1–F5 | the project's checks pass; `make -C firmware/handpan` builds |
| M3 | Frederik checks it on the Orba | by hand: user stories 1–5; is the flash soft enough, and easy to see? |

## Decision records

Taken with Frederik:

- **A soft white flash of all 8 LEDs.** Frederik picked it over the menu map, a filling ring and a haptic tick. White
  is no color of a menu, so it does not look like a setting.
- **The flash marks the damp of "A".** The damp already is the moment a pad can open setup (PRD 0013). No new time.

Taken by Claude, for Frederik's check:

- **No flash when a chord finger lifts after 400 ms.** "A" and a pad held, the pad lifted after the damp: setup is
  ready, but no flash comes. The flash marks the moment of the damp only. Simple, and rare (open question 1).
- **No flash on the touch on "A" that closed a setting.** That touch opens setup at once (PRD 0013), so a flash at
  400 ms would come late and say nothing.

## Test session

| # | Image | Milestone | What Frederik does | Result |
| --- | --- | --- | --- | --- |
| 1 | `orba` | M3 | User stories 1–5, with the band and the room sound on and off | Is the flash soft enough, and easy to see? Does it come at the right time? **Done:** Frederik: "it's perfect. much faster navigation for me" |

## Open questions

1. Must the flash come when a chord finger lifts after 400 ms and "A" stays held? Built only when M3 shows it is
   needed.
2. Is the flash enough without a haptic tick?

Answered (M3): the flash is enough, its values stay (64, 250 ms). Question 1 did not come up; no change.
