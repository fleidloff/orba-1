# Experiment PRD 0007: Marble maze, a second firmware

- Status: parked. Was PRD 0016. Built on the branch `feat/prd-0016-maze` (pushed, not merged) and
  played in tests 1 and 1b: it works, but it was not as fun as Frederik hoped. Test 2 (`labyrinth`, all 8 levels,
  daily use) was not done
- Owner: Frederik
- After: [PRD 0014](../prds/0014-third-root-octave.md) and [PRD 0015](../prds/0015-battery-reading.md) are checked
  (never two unchecked PRDs)
- Changes: nothing in `firmware/handpan`. A second firmware next to it.
- Touches: `firmware-2` (new: Makefile, `link.ld`, copies of the shared modules, `maze.c`, the game modules),
  `tools/test_maze.c`, `tools/render_maze.c` (new), `tools/read_status.py` (the new image numbers),
  [architecture.md](../docs/architecture.md) and [hardware.md](../../hardware/hardware.md#development-loop) (two firmwares),
  `CLAUDE.md` (commands)

## Problem

When Frederik shakes the Orba from left to right, the side knock of PRD 0003 sounds and feels as if a marble rolls
inside the body. Our firmware is an instrument only. There is no game on the Orba.

The Orba has all parts for a tilt maze without a screen: an IMU for tilt and knocks, a vibration motor, a speaker,
8 RGB LEDs and 8 pads. The concept is in [Appendix: the concept](#appendix-the-concept-frederik).

## Goal

1. A second firmware: a marble maze that Frederik plays with tilt, hearing and touch only, without a phone.
2. The walls are invisible. The player feels and hears them, and learns the maze by memory.
3. The handpan firmware (`firmware/handpan`) does not change. Frederik flashes the one he wants.

## Users

| User | Wants |
| --- | --- |
| Frederik | a game for the hands and the ears, on the Orba he carries anyway |

## User stories

1. I switch the Orba on. The LED of pad 1 breathes softly in the color of level 1. I tilt the Orba to the left. I hear and feel the
   marble roll, with a soft tick at each cell. It hits a wall: a low thud and a hard pulse.
2. I explore the 3×3 maze as long as I want. No timer, no penalty. The marble falls into the goal hole: I hear a
   short fanfare and the LEDs blink in the level color. Level 2 starts at once: a new color, pads 1 and 2 light, a
   4×4 grid.
3. The marble stops at a low obstacle: a brighter knock, a shorter pulse. I tap the bottom. The marble jumps over it.
4. I play the campaign again the next day. Level 1 is the same maze as yesterday, so my hands remember it.

## Scope

### In scope

- The folder `firmware-2`, with its own Makefile and build output `build/fw2/`. It copies the modules it needs from
  `firmware/handpan` ([How it works](#a-second-firmware-in-this-repository)).
- A test image (ends in DFU, for the status block) and a daily image (no end, watchdog, crash restart), as in
  PRD 0004.
- The daily-use basics, copied: power button, auto-off, battery gauge, the charger rule of
  [ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md), volume buttons, speaker and headphones.
- Tilt control of a marble in an N×N maze. Level 1 is 3×3; each level adds 1 to N.
- Feedback: rolling, walls, obstacles, jump, goal, by sound, vibration and LEDs.
- The jump: a knock from below.
- A campaign of 8 fixed mazes.
- Host checks: maze generator, marble physics, sounds as WAVs.

### Out of scope

- Shared code between `firmware/handpan` and `firmware-2`. Only when the maze is a success, in a later PRD.
- Both firmwares in one image, or a switch between them without DFU.
- A penalty: no level back, no time limit, no lives.
- The endless mode (random mazes) and a pad gesture to pick it: an idea for later.
- A phone app, Bluetooth, MIDI.
- Changes to `firmware/handpan`.

## How it works

First guess. The milestones set the numbers.

### A second firmware in this repository

Yes, this works. The build of `firmware/handpan` is one Makefile and a linker script; nothing outside the folder depends on
it, except the host tools.

- `firmware-2` gets a copy of: `board.c/h`, `leds.c/h`, `imu.c/h`, `capsense.c/h`, `touch.c/h`, `power.c/h`,
  `daily.c/h`, `bump.c/h`, `modal.c/h`, `audio.c/h`, `link.ld` and a Makefile.
- `audio.c` includes the handpan, drums, ambience, room and rain stick today. The copy mixes the maze sounds
  instead.
- New: `maze.c` (main loop, both images), `grid.c/h` (generator and level data), `marble.c/h` (physics),
  `sfx.c/h` (the sounds).
- Images: `maze` (test, image number 50) and `labyrinth` (daily, 51: `maze.c` built with `DAILY`). The daily file
  is `labyrinth.bin`, so its name never mixes up with `orba.bin`. The status block stays the same, so
  `tools/read_status.py` reads both firmwares.
- One firmware is on the Orba at a time. To change, Frederik flashes the other one in DFU, as today. The way back to
  stock 0.15.13 does not change.
- Settings: the maze saves nothing, so it does not copy `settings.c` and never writes flash sector 3. The handpan
  settings there stay as they are while the maze is on the Orba. Every start of the maze is level 1, at the default
  volume.

### Maze

- A perfect maze (exactly one way between two cells), made by a recursive backtracker from a seed. Start in one
  corner, goal in the opposite corner.
- Campaign: level L uses the fixed seed L. The maze is the same each time, and costs no flash for tables.
- Obstacles: some walls on the way to the goal become low walls. A jump crosses a low wall, never a full wall.

### Marble

- The accelerometer gives the tilt: X and Y lie in the plane of the pads, so gravity on X and Y is the slope.
- North is the USB port, in the middle between pad 1 and pad 8. Tilt the USB side down: the marble rolls north. The
  player holds the Orba with the USB port away from them, as a wooden labyrinth board. M2 finds the direction of the
  USB port in the IMU's X-Y plane.
- The marble has a position and a speed in cell units. Slope accelerates it, friction slows it, a top speed limits
  it. A dead zone of a few degrees keeps it still when the Orba lies flat.
- Wall: the marble stops with a small bounce. The strength of the thud and the pulse follows the speed.
- Jump: a knock from below, with the direction rule of PRD 0010 (|Z| above 1.5 times |X| and |Y|). The concept says
  1.0 g. PRD 0010 measured handling up to 1.4–1.5 g, and tilting is handling. So the first guess keeps 1.5 g, and M2
  checks if tilting gives false jumps.

### Feedback

| Event | Sound | Vibration | LEDs |
| --- | --- | --- | --- |
| Rolling | soft roll noise, level by speed | none, or very low | |
| Next cell | short soft tick | 20–30 % for 30 ms | |
| Full wall | low thud | 100 % for 50 ms | |
| Low wall (obstacle) | brighter knock | 65 % for 30 ms | |
| Jump | short rising sound | one pulse at take-off and at landing | |
| Goal (the marble falls into the goal hole) | falling sound, then a rising fanfare | strong pulses on the beat | blink in the level color, then the new color |

- Level colors: 8 colors, one per campaign level.
- Level number: level L lights the LEDs of pads 1 to L in the level color (level 1: pad 1; level 8: all 8).
- Breathing: the lit LEDs pulse softly all the time. First guess: one breath in 4 s, from 40 % to 100 % of the
  level brightness. The goal blink and the final rainbow replace it for their time.
- The sounds use `modal.c` (modes and noise), as the handpan does.

## Requirements

| ID | Requirement |
| --- | --- |
| F1 | `make -C firmware-2` builds `build/fw2/maze.bin` and `build/fw2/labyrinth.bin` (the daily image, the counterpart of `orba.bin`). Each fits the 48 KB of code flash. `make -C firmware/handpan` and its images do not change. |
| F2 | Both images keep the battery safe: the charger stays off unless `power_task` runs the stock rule ([ADR 0005](../adrs/0005-charger-off-unless-the-stock-rule-runs.md)). The daily image has the power button, auto-off, gauge, watchdog and crash restart of PRD 0004. Tilting counts as use for auto-off. |
| F3 | The test image ends with Vol+ and Vol− held 2 s, into DFU. `tools/read_status.py` reads its status block and log. |
| F4 | Level L is a perfect maze of (L + 2) × (L + 2) cells, from start to goal. The campaign has 8 levels (3×3 to 10×10), one per LED color. Campaign level L is the same maze on every start. |
| F5 | Tilt moves the marble. Flat (within the dead zone) it stays still. It never passes a full wall. |
| F6 | A knock from below makes the marble jump. A jump crosses a low wall, never a full wall. Tilting alone never jumps (M2). |
| F7 | Each event of the [feedback table](#feedback) plays its sound, vibration and LEDs. A full wall and a low wall sound and feel clearly different. |
| F8 | At the goal: the fanfare and the blink, then the next level starts by itself with the next color and N + 1. After campaign level 8: a longer final fanfare and a rainbow animation on the LEDs, then the campaign starts again at level 1. |
| F9 | No penalty: the player explores a level as long as they want. Only the goal ends a level. |
| F10 | Host checks: `tools/test_maze.c` checks the generator (every maze perfect and solvable; campaign seeds stable) and the marble (no pass through a full wall at top speed; the dead zone; the jump). `tools/render_maze.c` renders each sound as a WAV in `build/host/maze/`. |
| F11 | The audio load stays within 40 % ([ADR 0007](../adrs/0007-audio-load-budget-40-percent.md)). |
| F12 | The maze saves nothing and never writes flash sector 3. Every start is level 1. The handpan settings survive a round trip to the maze and back. |
| F13 | The LEDs of pads 1 to L glow in the level color and breathe softly ([Feedback](#feedback)). No other LED is lit while the game runs. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | `firmware-2` with the copied modules and an empty game: LEDs in the level color, battery safe, power button, ends in DFU | F1, F2, F3: Frederik flashes `maze.bin`, reads the status block, flashes `build/fw/orba.bin` back |
| M2 | Record: the test image logs tilt (X, Y, Z) and knocks while Frederik tilts slowly, tilts fast, shakes left and right, and taps the bottom | from the log: the dead zone, the slope for a good speed, how many false jumps with 1.5 g. If tilting gives jumps, a decision with Frederik |
| M3 | F4, F5, F6 as checks in `tools/test_maze.c` | they fail before the code exists **Done:** 18 checks pass; the campaign checksums recorded |
| M4 | F7, F8, F9 sounds rendered on the Mac | Frederik likes them by ear **Rendered:** 10 checks pass; waiting for Frederik's ear |
| M5 | F1–F13 in `firmware-2`; architecture.md and hardware.md updated for two firmwares | the project's checks pass; the firmware size **Done:** 18.5 KB of 48 KB; all host checks pass except `render_rainstick` F5 (fails already on the branch base, after commit 27edd57) |
| M6 | Frederik plays the user stories on the Orba | by hand; `isr_max_cycles` at most 115,200 (40 %). Then flash `build/fw/orba.bin` back (the way back is stock 0.15.13, [hardware.md](../../hardware/hardware.md#development-loop)) |

## Built

On branch `feat/prd-0016-maze`. Size: `maze.elf` 18,488 bytes of code, `labyrinth.elf` 18,552, of
48 KB. RAM: 2.5 KB of DTCM.

- `firmware-2`: copies of `board`, `leds`, `audio`, `imu`, `capsense`, `touch`, `power`, `daily`, `bump`, `modal`
  and `link.ld` from `firmware/handpan` (no `settings.c`: the maze saves nothing, F12). `audio.c` mixes `sfx.c` and the
  limiter only (`AUDIO_PARTS` 2). `Makefile`: `build/fw2/maze.bin` (image 50) and `build/fw2/labyrinth.bin` (51,
  `DAILY`), both from `maze.c` (F1).
- `grid.c`, `grid.h`: a recursive backtracker on an explicit stack; when it reaches the goal, the stack is the way.
  Level L: (L + 2) x (L + 2), seed 0x9E3779B9 x L + 0x7F4A7C15, L / 2 low walls spread over the passages of the way,
  never the first or the last (F4). So from level 2 the goal needs a jump.
- `marble.c`, `marble.h`: one step per accelerometer sample (416 Hz). 30 cells/s² per g of slope beyond a dead zone of
  0.05 g (about 3 degrees), friction 1.2 /s, top speed 6 cells/s; at 10 degrees it rolls about 3 cells a second (20
  and 4 until test 1: the cells are 1.5 times smaller now). Radius 0.2 cells. A full wall sends back a quarter of the
  speed, a low wall stops the marble; a contact slower than 0.3 cells/s is silent. A jump lasts 0.5 s; in the air a
  low wall does not stop it, and it flies over the hole. The hole fills the goal cell: the marble falls in when it
  rolls into that cell (F5, F6, F8). Until test 1 the hole was a circle of 0.22 cells in the middle of the cell, and a
  marble that rolled along a wall passed it.
- `sfx.c`, `sfx.h` (F7, F8): rolling (filtered noise around 520 Hz, level by speed, 12 dB quieter since test 1); tick (2.1 and 3.3 kHz, 6 ms);
  full wall (150, 235, 370, 610 Hz, 20–70 ms, a soft mallet and a short noise burst); low wall (640 Hz to 2.7 kHz,
  10–30 ms); jump (a sine from 350 to 900 Hz in 140 ms); landing (the low wall, soft); goal (a sine falling from 1000
  to 220 Hz in 220 ms, the marble in the hole, then D5 F#5 A5 D6 as bells, 120 ms apart); final (the same, then A5
  D6 and a D6 F#6 A6 chord).
- `maze.c`: the slope is the accelerometer low-passed with 40 ms (so the motor and knocks do not steer), projected on
  north and east. North: `NORTH_X`, `NORTH_Y`, a first guess (IMU +Y) until M2. A knock from below (`bump.c`, the
  rule of PRD 0010, 1.5 g) is a jump; a side knock does nothing. Vibration (always on): tick 25 % for 30 ms, full wall
  40–100 % for 50 ms by speed, low wall 65 % for 30 ms, jump 40 %, landing 50 %, a 100 % pulse on each fanfare note.
  LEDs (F13): pads 1 to L in the level color, breathing from 40 % to 100 % in 4 s; the goal blinks all 8 every
  150 ms; after level 8 a rainbow. Goal: 1.8 s, the final 4 s, then the next level (after 8: level 1). Volume:
  start at 40 %, Vol+ / Vol- 5 % (held, they repeat), a ring gauge; both buttons the charge gauge, held 2 s in the
  test image: DFU. Power button, auto-off (a touch, a button, a knock or a rolling marble counts as use), low battery
  (pad 8 dim red), the charger rule and the crash restart as in `play.c` (F2, F3). Pad touches only keep knocks from
  a pad strike off the jump (the touch guard of `bump.c`).
- `tools/test_maze.c` (M3, F10): 19 checks. The generator: sizes, every campaign maze perfect, L / 2 low walls, from
  level 2 the goal needs a jump, the campaign checksums recorded, 2000 random mazes perfect. The
  marble: dead zone, top speed, a full wall at full slope, random tilts and jumps through all 8 levels (never through
  a full wall, a low wall only in the air; a step through a corner moves along x, then y), the jump at 10 degrees
  over a low wall, no jump through a full wall, the hole (also for a marble that rolls along a wall, the miss of test
  1).
- `tools/render_maze.c` (M4, F10): `build/host/maze/sounds.wav` (tick, soft and hard wall, soft and hard low wall,
  jump, landing, goal), `game.wav` (a short game), `goal.wav`, `final.wav`, `jump.wav`; 10 checks: harder is
  louder, the full wall lower than the low wall (560 against 1340 zero crossings a second), the tick soft, the hits
  below −40 dB after 600 ms, the rolling grows with the speed and stays 20 dB under a wall hit, the fanfares, the jump
  short, no sound alone over 0.95 (the loudest: the final, 0.66).
- `tools/read_status.py`: the log format of images 50 and 51.
- [architecture.md](../docs/architecture.md#build-and-run), [hardware.md](../../hardware/hardware.md#development-loop): the
  second firmware.

Not checked: north (M2), daily use (M6).

Test 1 (`maze`, 126 s on USB, ended by the buttons): M1 and F11 pass. The image starts, pad 1 breathes,
the marble rolls, walls and jumps work; the slowest audio block took 33,634 cycles (29 % of 115,200). Level 1 was won
in 16 s. 21 knocks from below gave 20 jumps (one came in the air), 1 side knock; the largest shake without a knock
was 4.1 g. Frederik held the Orba at about 22 degrees most of the time (half the tilt rows above 0.38 g); about 1.3 s
between wall hits. The north holds were not done, so north is still the guess; for an invisible maze it only has to
stay the same. Frederik: "nice but not as nice as I hoped". Three changes:

- The maze felt too wide: the cells are 1.5 times smaller (Frederik picked smaller cells over a bigger marble).
- The rolling was too loud: 12 dB quieter, "you should notice that it's rolling but not more".
- Level 2 was not finished. The log shows the jump over the low wall (at 87 s) and the marble in the goal cell three
  times, always at a wall (x or y 3.8 cells), 0.3 cells from the middle: the hole of 0.22 cells missed it. The hole now
  fills the goal cell.

## Test session

| # | Image | For | Do | Check, result |
| --- | --- | --- | --- | --- |
| 1 | `maze` | M1, M2, F2, F3, F6 | First listen on the Mac: `build/host/maze/sounds.wav`, `game.wav`, `final.wav`. Flash `build/fw2/maze.bin`. On USB: pad 1 breathes blue. Hold the Orba flat for 5 s. Then, with 3 s still between them: the USB side down (about 20 degrees), the side 90 degrees clockwise from it down, flat. Then tilt slowly in a circle for 10 s, tilt fast for 10 s, shake left and right for 10 s. Then 10 fingertip taps from below. Then play levels 1 to 3 (as far as it goes). End with both volume buttons held 2 s, read the status | From `log_50.csv`: the tilt rows (kind 0) while the USB side is down give `NORTH_X`, `NORTH_Y`; the next hold says if east is mirrored. Kinds 1 and 2 (side knocks, from below) while shaking: false jumps; `debug[3]` jumps, `debug[4]` side knocks, `debug[9]` the largest shake without a knock. `isr_max_cycles` at most 115,200 (F11). Frederik: the sounds on the Mac and on the Orba; the speed of the marble. Then flash `build/fw/orba.bin` back |
| 1b | `maze` | the changes of test 1, M2 | Flash `build/fw2/maze.bin`. Play levels 1 to 3: the speed of the marble, the rolling sound, the goal of level 2. If you want north measured: hold the USB side down for 3 s, then the side 90 degrees clockwise down for 3 s. End with both volume buttons held 2 s, read the status | Frederik: the walls come soon enough, the rolling is just audible, level 2 ends in the hole. Then flash `build/fw/orba.bin` back. **Result:** 92 s. Level 1 in 6 s (16 s in test 1), level 2 in 38 s with 4 jumps; the marble fell into the hole as it rolled into the goal cell. Level 3 played for 45 s, not finished. Half the tilt rows above 0.38 g, as in test 1. No north holds in the log, so north stays the guess. Frederik read the status himself and flashed `orba.bin` back. Frederik: the smaller cells and the quieter rolling are "good now" |
| 2 | `labyrinth` | M6, F2, F7–F9, F13 | After test 1 sets north: flash `build/fw2/labyrinth.bin`. On battery: play all 8 levels and the final, use the volume buttons, the charge gauge, the power button. Then leave it for 10 minutes (auto-off) | By hand: the user stories. Then flash `build/fw/orba.bin` back; the handpan settings are as before (F12). The way back is stock 0.15.13 ([hardware.md](../../hardware/hardware.md#development-loop)) |

## Decision records

Taken with Frederik:

- **A copy in `firmware-2`, no shared code yet.** We do not know yet if the maze is a success. A shared library now
  would change `firmware/handpan` for a game that may stay an experiment. If the maze works, a later PRD extracts the
  shared modules.
- **No penalty.** The concept had "Fehltritt" (one level back, a red flash). Frederik dropped it: the player explores
  as long as they want, and the marble falls into the goal hole to reach the next level.
- **The campaign has 8 levels, 3×3 to 10×10.** One level per LED color. Larger mazes are likely too hard to learn
  without a screen. After level 8, a final show (longer fanfare, rainbow LEDs), then level 1 again.
- **North is the USB port** (between pad 1 and pad 8). Tilt the USB side down to roll north. ("Away from "A"" first:
  "A" is the center pad, so it gives no direction.)
- **The LEDs show the level color and the level number, and breathe.** Level L lights pads 1 to L. A soft
  breathing pulse shows that the game runs.
- **Smaller cells after test 1.** The maze felt too wide. Frederik picked smaller cells (the marble 1.5 times
  faster in cells) over a bigger marble, which would shorten only the way to a side wall.
- **The rolling is just audible.** After test 1: "you should notice that it's rolling but not more".
- **Nothing is saved.** Every start is level 1. Level 1 is short, and the handpan settings stay safe.
- **No endless mode in the first prototype.** It is an idea for later. So there is no mode pick at start.

Proposed by Claude, for Frederik's review:

- **The whole game in the first image, M1 and M2 in one test.** The game costs 18 KB and needs no setting from the
  Orba except north and the speed. So test 1 checks the bring-up (M1), records the tilt (M2) and plays the first
  levels at once. If the log shows a wrong north, only two numbers change.
- **Vibration always on.** In the handpan it is a setting, off at the first start. In the maze the walls are felt,
  so the motor is part of the game.
- **A side knock does nothing.** Only a knock from below jumps.
- **The hole fills the goal cell.** A smaller hole needs a fine aim, and you cannot see the marble. A marble that
  rolls along a wall missed the hole of 0.22 cells in test 1.

- **Fixed seeds, not drawn tables.** Campaign level L is the generator with seed L. The maze is the same each time,
  and the flash stays free. A later endless mode needs only a random seed.
- **The jump uses the PRD 0010 rule and 1.5 g, not 1.0 g.** Handling and tilting reach 1.4–1.5 g. M2 checks it.

## Open questions

None at the moment.

## Appendix: the concept (Frederik)

The original text, unchanged.

> Projektkonzept: Orba-Tilt-Labyrinth (Custom Firmware)
>
> 1. Grundprinzip
>
> * Plattform: Artiphon Orba (Stand-Alone, keine Smartphone-App erforderlich).
> * Steuerung: Hauptsächlich über Neigung (Tilt) des Orba, wodurch eine virtuelle Kugel durch ein Labyrinth navigiert
>   wird.
> * Feedback: Kombination aus akustischem Feedback (Sounds) und haptischer Rückmeldung (Vibration).
>
> 2. Level-Struktur & Modi
>
> * Spielfeld-Skalierung:
>   * Level 1 startet mit einem 3x3 Grid.
>   * Mit jedem geschafften Level erweitert sich das Grid (4x4, 5x5, etc.).
> * Modi:
>   * Kampagnen-Modus: Feste Levelstrukturen zur Förderung des Muskelgedächtnisses und des Meisterschaftsgefühls.
>   * Endlos-Modus: Zufällig generierte Labyrinte für unendlichen Wiederspielwert.
>   * Modus-Wechsel: Umschalten zwischen den Modi über eine spezifische Geste auf den Pads beim Starten (z. B. langes
>     Drücken/Tastenkombination).
>
> 3. Haptisches & Akustisches Feedback
>
> * Navigations-Feedback: Subtiles akustisches/haptisches Feedback beim Rollen der Kugel.
> * Unsichtbare Wände:
>   * Barrieren werden durch sofortiges Feedback spürbar.
>   * Tiefer Blockier-Sound + harter Vibrationsimpuls bei Wandkontakt.
>   * Fehltritt/Abkommen vom Weg setzt den Spieler um ein Level zurück (kurzer roter LED-Impuls +
>     Zurückkuller-Vibration).
> * Vertikaler Sprung (Klaps von unten):
>   * Klaps auf die Unterseite (Schwelle ab ca. 1,0 g) lässt die Kugel über Hindernisse springen.
>   * Unterscheidung Wand vs. Hindernis: Tiefe Frequenz für feste Wände, hellerer/höherer Impuls für überwindbare
>     Hindernisse.
>
> 4. Visualisierung & Erfolgsmeldung
>
> * LED-Anzeige: Die 8 RGB-LEDs des Orba zeigen die aktuelle Ebene/Farbe des Levels an.
> * Level-Abschluss (Winning-Feeling):
>   * Erreichen des Ziels löst eine triumphale Sound-Sequenz und eine blinkende Farb-Animation in der Level-Farbe aus.
>   * Nahtloser Übergang in das nächste Level (mit neuer Farbe und erweitertem Grid).
