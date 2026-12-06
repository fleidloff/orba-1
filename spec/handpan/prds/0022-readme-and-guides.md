# PRD 0022: A README and guides for players and developers

- Status: done, on `feat/prd-0022-readme-and-guides`. Frederik waived the play-through (M2) and the read
  as a stranger (M5): "no need to check everything perfectly. We mark the whole repo as risky anyways"
- Owner: Frederik
- Touches: `README.md` (new), `LICENSE` (new, MIT), `tools/render_sample.c` and `docs/orba-sample.m4a` (new), `release/` (new, Frederik's), `docs/manual.md` (new), `docs/how-we-did-it.md` (new), `docs/development.md` (new),
  `CLAUDE.md` (links), `spec/handpan/docs/` (links only, no moved content).

## Problem

The repository has no README. A visitor to `fleidloff/orba-custom-fw` sees folders and nothing else.

All the knowledge exists, but it is written for us:

- `CLAUDE.md` is an index for Claude. It lists PRDs and branches, not what the Orba does now.
- What the firmware does for a player is spread over 20 PRDs (0003–0021). Some PRD text still holds ideas Frederik
  dropped later (see PRD 0007, F9 and F10). No page says "this is how you play it today".
- `spec/hardware/reverse-engineering.md` and `spec/hardware/hardware.md` hold the full story and the measurements, but as
  reference tables. They are hard to read as a story.
- The way to build, flash and get back to stock is in `spec/hardware/hardware.md`, step 4 of the development loop. It
  assumes the backups in `build/device/`, which only exist on Frederik's Mac.
- A new Orba owner cannot start safely. Nothing tells them to read their own flash backup first, and nothing tells
  them that only HW version 1 has been tested.

## Goal

1. A visitor understands in one minute what the project is, what it sounds like, and if it is for them.
2. An Orba owner gets our firmware on their Orba, and back to stock, with only the README and the guides.
3. A player learns every pad, menu and gesture from one manual.
4. A reader enjoys the story of how we found the hardware, with the measurements that surprised us.
5. A developer forks the repository, builds, runs the checks, and adds a feature by our rules.

## Users

| User | Wants |
| --- | --- |
| Orba owner | to give the Orba a second life after Artiphon's end of support, without risk |
| Player | to know what each pad, menu and gesture does |
| Curious reader | the story: how you get your own code onto a closed device |
| Developer | to fork, build, test on the host, and flash without bricking the Orba |
| Frederik | one place to send people to |

## User stories

1. I find the repository. I read the abstract and listen to a short sound sample. I know what it is.
2. I own an Orba. I follow the quick start: install the tools, back up my flash, build, flash `orba`, play. If I do
   not like it, I follow "Back to stock" and my Orba is as before.
3. I play. I open the manual and find out how to change the octave, open the ambience menu, or start the band.
4. I read "How we did it". I see the path from a USB scan to our own firmware, the mistakes, and the numbers.
5. I am a developer. I read the development guide. I build, run the host checks, add a module, and test it with a
   test image and the status block.

## Scope

### In scope

- `README.md`: abstract, sound sample, status, quick start, back to stock, links to the 3 guides.
- `LICENSE`: MIT.
- `release/`: the folder for the released `orba.bin`. Frederik copies the binary there, and only when he wants to
  release.
- `docs/manual.md`: the player's manual for `orba` as it is on `main`.
- `docs/how-we-did-it.md`: the reverse-engineering story, with the measurements.
- `docs/development.md`: how to develop, for forks.
- Links from `CLAUDE.md` and `spec/handpan/docs/` to the new pages.

### Out of scope

- Firmware changes.
- A website, a video, or a hosted page. Markdown in the repository only.
- A second language.
- Moving or rewriting `spec/handpan/docs/`. The guides link to it for details. They do not copy its tables.
- Copying a new `orba.bin` into `release/`. Frederik does this by hand. No script, no CI job.
- A `make check` target for all host checks (not now).

## Requirements

### README

| ID | Requirement |
| --- | --- |
| F1 | An abstract of at most 5 sentences: what the Orba 1 is, that Artiphon ended support in 2025, what our firmware does (a 9-note handpan with drums, bass and ambience), and that it runs on the STM32 only (ESP32 and CapSense keep their stock firmware, ADR 0001). |
| F2 | A short sound sample, at most 1 MB, made by a host renderer (`tools/render_sample.c`, mixed as `audio.c`), linked from the README. Three parts (Frederik): the handpan alone; drums, a drone and the handpan; the busiest drums (8), the busiest bass (8) and the handpan. |
| F3 | A status section: what works, what is not done (Bluetooth, MIDI, the stock app, the looper), and which board versions are tested (HW 1 only). |
| F4 | A quick start with two paths. Player: install `dfu-util`, put the Orba in DFU (Vol+ at power-on), back up the flash (the read commands of `hardware.md`), flash `release/orba.bin`, play the first notes. Developer: also install `arm-none-eabi-gcc` and Python 3, build, flash `build/fw/orba.bin`. Every command in its own code block. |
| F5 | "Back to stock" next to the quick start, not hidden in a guide. The only way back is the user's own flash backup, made in the quick start before the first flash. The quick start says: no backup, no flash. The Orba app's update is not named as a way back (not tested with our firmware). |
| F6 | Near the top of the README, before the quick start: the whole project is experimental, and everything a user does with it is at their own risk. No warranty, not affiliated with Artiphon. Then, before the first flash command: never write option bytes, never send `?` or `w`, the battery rule (ADR 0005). |
| F7 | Links to the manual, "How we did it" and the development guide, each with one line on what it holds. |
| F8 | A map of the repository: `firmware/handpan`, `tools/`, `spec/handpan`, `docs/`, `build/` (git-ignored). |
| F9 | The rule that Artiphon's firmware is never in the repository: each user extracts it from their own Orba app (`tools/extract_stock_fw.py`). |
| F10 | `LICENSE` holds the MIT license, copyright Frederik Heins, 2026. The README names the license in one line. |
| F11 | The README says that `release/orba.bin` is the last build Frederik released, and that it can be older than `main`. Until Frederik copies the first binary, the player path says "no release yet" and points to the developer path. |

### Manual

| ID | Requirement |
| --- | --- |
| F12 | Covers every control of `orba` on `main`: the 9 notes and scales, roots and octaves (D2 to D5), chords with "A", the menus (opening tap toggles, PRD 0006), the band (drums and bass, PRD 0009), handpan sounds and hand drums on pad 4, drones and the ambience menu on pad 3, the tak from below, the rain stick, strike dynamics, volume, power, auto-off, the battery gauge colors, saved settings. |
| F13 | Each fact is checked against the code on `main` (`play.c`, `controls.c`, `daily.c`), not only against the PRD text. |
| F14 | A pad-layout picture (a diagram in the file, or an SVG in `docs/`) with the 8 pads and "A". |
| F15 | A table "I want to … → do …" for the most common actions. |
| F16 | A short "Problems" section: the Orba does not start, no sound, DFU mode, back to stock. |

### How we did it

| ID | Requirement |
| --- | --- |
| F17 | Tells the path as a story, from `system_profiler` to our own daily firmware (the 15 steps of `reverse-engineering.md`, then PRDs 0002–0004). |
| F18 | The mistakes and what they taught (the chip three times, the boot address, the LED one pad off, timeouts in loop passes), with links to the reference. |
| F19 | A section of measurements that surprised us, each with its number and how we measured it. Candidates: 64 KB of flash where DFU shows 512 KB; 459 CapSense frames a second on the edge against 2,770 (89 % repeats) when polled; knocks at 2.1–5.6 g against pad strikes at 2.1 g or less; the battery reading 7 % low; the audio load (busy case 36.4 % of 40 %); 1,068 bytes of flash free; the soft pad 8–10 dB quieter by ear at the same rms; a rain-stick crackle peaking at 21 times its rms. |
| F20 | Names the tools (Capstone, Ghidra headless, `sim.py`, `annotate.py`) and links `tools/re/`. |

### Development guide

| ID | Requirement |
| --- | --- |
| F21 | Setup: toolchain, the backup of the own device before anything else, the stock extraction. |
| F22 | Build: the images (`orba`, `play`, test and probe images), `COLD` and `HOT` (ADR 0009), the flash limit and `arm-none-eabi-size`. |
| F23 | The host checks: how to run all of them, what each checks, the WAVs they write. |
| F24 | The test loop on the device: a test image, the status block and test log (`read_status.py`), flash `orba` back. |
| F25 | The rules for new code (links to `architecture.md`: audio budget 40 % in ADR 0007, no HAL in ADR 0002, per-sample rules) and the hard rules of `CLAUDE.md` that matter for a fork. |
| F26 | The spec workflow: PRDs, experiment PRDs, ADRs, templates, Conventional Commits. |

### All pages

| ID | Requirement |
| --- | --- |
| F27 | ASD-STE100 simplified technical English, as the specs. |
| F28 | Every command in the README and the guides runs as written on a clean clone (except the device steps, which Frederik runs). |
| F29 | No fact is copied from `spec/handpan/docs/` in more than one sentence. The guides link to the reference for details. |

## Milestones

| M | What | Check |
| --- | --- | --- |
| M1 | README (F1–F11, F27–F29) | the quick start runs on a fresh clone up to the flash step; links resolve |
| M2 | Manual (F12–F16) | every control checked against the code; Frederik plays through the "I want to …" table |
| M3 | How we did it (F17–F20) | every number traced to `spec/handpan/docs/` or a PRD |
| M4 | Development guide (F21–F26) | all host checks run with the commands in the guide |
| M5 | Frederik checks it | he reads it as a stranger would |

Done (Claude):

- M1: the quick start's commands up to the flash step ran on a fresh clone; the device steps (`screen`, the backup,
  the restore) come from `hardware.md` and are not run on an Orba in this PRD. All links and anchors resolve.
- M2: every control checked against `controls.c`, `play.c`, `daily.c`, `handdrum.c`. Three PRD texts were not the
  code: the drums have no clave (wood block and rim), the slap needs no hard strike, the opening tap of the drum menu
  stops drums that play.
- M3: every number traced to `spec/handpan/docs/` or a PRD.
- M4: all 12 host checks and `make -C firmware/handpan` ran with the guide's commands on a fresh clone. Found: the 2
  bit-for-bit hashes of `render_handpan` hold on arm64 only (x86_64 does not fuse `a * b + c`); the guide says so.

## Decision records

Taken with Frederik:

- **MIT license.** Without a license nobody may legally fork the repository.
- **A prebuilt `orba.bin` in `release/`.** A player can then skip the toolchain. Frederik copies the binary by hand,
  and only when he wants to release, so `release/` never follows `main` by itself.
- **No `make check` now.** The guide lists the 12 host-check commands as `CLAUDE.md` does.
- **The own backup is the only way back to stock.** The Orba app's update is not tested with our firmware on the
  Orba, so the README does not offer it.
- **Experimental, at the user's own risk.** The README says so near the top, before any command.
- **The repository is not public yet.** This PRD prepares the public release. Frederik makes it public himself,
  after M5.
- **No photos.** Frederik does not open his Orba, and the online photos are not ours. The pad layout is a diagram
  (F14).
- **The guides go in `docs/`.** They are pages for readers, apart from the living specs in `spec/handpan/docs/`.

## Before the repository goes public

Checked on all branches (`git log --all`):

- No Artiphon file is in the history: no `.hex`, `.bin`, `.cyacd`, no file from `build/`. No blob is larger than
  200 KB.
- All 91 commits carry a work address as author and committer. Public history shows it. A rewrite to
  `orba@frederik-leidloff.de` was done and undone (Frederik: "for now it doesn't really matter").
  Rewriting changes every commit hash, so it is easiest before the first public push.
- Old commits hold `tools/__pycache__/*.pyc` and `tools/re/__pycache__/*.pyc`. They are no longer tracked and are
  harmless.

## Open questions

1. **The author address in the public history.** Keep the work address, or rewrite it before the repository goes
   public? On hold.
