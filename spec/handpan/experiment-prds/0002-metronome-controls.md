# Experiment PRD 0002: Metronome controls on the 8 pads

- Status: parked. We build the handpan ([PRD 0003](../prds/0003-handpan-with-9-notes.md)) instead.
  Was PRD 0002, decided with Frederik. Needs our own firmware
  ([PRD 0001](../prds/0001-own-firmware-on-the-orba-1.md))
- Owner: Frederik
- Builds on: the pads (CapSense), the center "A", the 8 pad LEDs, the audio out, the volume buttons, the haptic motor
  (TIM3 CH1 PWM on PC6), the IMU (shake)

## Problem

The first controls had one fixed function per pad and only four grooves. There was no room for more grooves, click
rhythms, swing or a mute. A tap tempo on two pads and a tempo up / down combination on pad 7 were hard to remember.

## Goal

1. In daily use, each pad has one function. You play, stop and change the groove without a menu.
2. "A" + a pad opens a sub menu. In a sub menu, the 8 pads are 8 choices or a dial. "A" alone always takes you
   back.
3. The labels on the Orba's cap stay useful: 5 PLAY, 6 REC, 7 BPM, 8 OCT.

## Main level

This is the default. The Orba starts here.

| Input | Action |
| --- | --- |
| Pad 1 | play the selected metronome rhythm (from sub menu 1) |
| Pad 2 | play the selected funk groove (from sub menu 2) |
| Pad 3 | play the selected rock / pop groove (from sub menu 3) |
| Pad 4 | play the selected latin / bossa groove (from sub menu 4) |
| Pad 5 (PLAY) | play / stop |
| Pad 7 (BPM) held + shake | set the tempo (see [A + 7](#a--7-tempo)) |
| Pad 6, 8 | not used yet |
| "A" alone | nothing (already at the main level) |
| Vol+ / Vol− | volume |

## Sub menus

Hold "A" and touch a pad to open its sub menu. In the sub menu, a pad selects a choice. You stay in the sub menu,
so you can try more choices. "A" alone goes back to the main level. After 10 s without a touch, the Orba also goes
back to the main level. The choices you made stay.

In a sub menu, pad 5 is a choice like the other pads, not play / stop. In the sub menus 1–4, touching a groove
starts it, so you can try the grooves. To stop, go back to the main level and touch pad 5.

| Open with | Sub menu | Pads 1–8 in the sub menu |
| --- | --- | --- |
| A + 1 | metronome rhythms | 8 click rhythms (see below) |
| A + 2 | funk grooves | 8 funk grooves |
| A + 3 | rock / pop grooves | 8 rock / pop grooves |
| A + 4 | latin / bossa grooves | 8 latin / bossa grooves |
| A + 5 (PLAY) | mute / unmute | pads 1–4 toggle one role: low, backbeat, time, percussion |
| A + 6 (REC) | swing | the pads are a dial: clockwise = more swing, 50–75 % |
| A + 7 (BPM) | tempo | the pads are a dial: clockwise = faster. Or shake the Orba in the tempo |
| A + 8 (OCT) | vibration | 8 strengths of the motor pulse on each beat, pad 1 = off |

### A + 1: metronome rhythms

| Pad | Rhythm |
| --- | --- |
| 1 | click on each beat, all the same |
| 2 | accent on 1, 4/4 |
| 3 | accent on 1, 3/4 |
| 4 | accent on 1, 6/8 |
| 5 | eighths, accent on 1 |
| 6 | triplets, accent on 1 |
| 7 | sixteenths, accent on 1 |
| 8 | backbeat: accent on 2 and 4 |

### A + 2 to A + 4: grooves

| Pad | Funk (A + 2) | Rock / pop (A + 3) | Latin / bossa (A + 4) |
| --- | --- | --- | --- |
| 1 | straight sixteenth funk | basic eighth rock | bossa nova |
| 2 | ghost-note funk | four on the floor pop | samba |
| 3 | New Orleans second line | half-time | son clave 3-2 (salsa) |
| 4 | disco funk | sixteenth hi-hat pop | rumba clave |
| 5 | half-time shuffle | blues shuffle (12/8) | cha-cha |
| 6 | linear funk | slow ballad (12/8) | mambo |
| 7 | soul / Motown backbeat | fast eighths (punk) | reggaeton / dembow |
| 8 | go-go | floor tom groove | afro-cuban 6/8 |

### A + 5: mute / unmute

Each pad toggles one role, not one instrument. A role has the same pad in every groove. The mute applies to all
grooves and stays when you change the groove.

| Pad | Role | Instruments |
| --- | --- | --- |
| 1 | low | kick, low conga |
| 2 | backbeat | snare, rim |
| 3 | time | hi-hat, shaker |
| 4 | percussion | clave, cowbell, wood |
| 5–8 | not used | |

### The dial (A + 6 and A + 7)

In the swing and tempo sub menus, the 8 pads are a dial. Move the finger from pad to pad around the ring. Clockwise
is more, counterclockwise is less. The value stops at the ends of its range.

| Finger | Swing (A + 6) | Tempo (A + 7) |
| --- | --- | --- |
| slow: 80 ms or more from pad to pad | 1 % a step | 1 BPM a step, a full turn is 8 BPM |
| fast: less than 80 ms from pad to pad | 5 % a step | 5 BPM a step, a full turn is 40 BPM |

The beat keeps playing, so you hear the new value at once. Each step flashes the pad you touch. The dial needs the
physical order of the pads around the ring. We confirm it when we read the pads.

### A + 6: swing

The dial sets the swing from 50 % (straight) through 66.7 % (triplet feel) to 75 % (hard shuffle). The swing delays
every second note of the groove's smallest straight note: the sixteenths in funk, the eighths in rock. Grooves on a
triplet grid (12/8, 6/8, triplets) ignore it. One setting for all grooves.

### A + 7: tempo

- **Dial:** see [the dial](#the-dial-a--6-and-a--7).
- **Shake:** shake the Orba in the tempo, like a shaker. The accelerometer finds the peaks. This replaces tap tempo.
  - At the main level: hold pad 7 (BPM) and shake. Without pad 7 held, a shake does nothing.
  - In the A + 7 sub menu: shake at any time. A shake counts as a touch for the 10 s timeout.
  - From 2 shakes on, the tempo is the average of the last 4 shakes. After 2 s without a shake, a new sequence
    starts.

### A + 8: vibration

The motor pin PC6 is a PWM channel (TIM3 CH1), so a strength is possible. A coin motor does not start below a
minimum duty, so the 7 levels start at that minimum. If the levels do not feel different, we fall back to on / off.

## Lights

- At least one light is always on while the Orba is on. It shows that the Orba is on.
- **Main level:** the pad of the playing category (1–4) glows dimly in the color of its sub menu while stopped.
  While the beat plays, it flashes bright on each beat and fades back, like breathing.
- **Sub menu:** all 8 pads glow in the color of the sub menu. The selected choice is bright. The beat keeps
  flashing on the selected pad. In the dial sub menus (A + 6, A + 7), the beat flashes on all pads. In A + 5, a
  muted role is off.
- **Beat colors:** the beats flash white, the downbeat flashes orange. No sub menu uses white or orange.

| Sub menu | Color |
| --- | --- |
| A + 1 metronome rhythms | cyan |
| A + 2 funk | magenta |
| A + 3 rock / pop | red |
| A + 4 latin / bossa | yellow |
| A + 5 mute | green |
| A + 6 swing | purple |
| A + 7 tempo | blue |
| A + 8 vibration | pink |

## Decision records

Taken with Frederik:

- **Single functions plus sub menus.** Pads 1–4 select a category, pad 5 plays and stops. "A" + a pad opens a sub
  menu. This replaces the first controls (one fixed groove per pad, no menu).
- **Four categories with 8 choices each:** metronome rhythms, funk, rock / pop, latin / bossa. This replaces the four
  fixed grooves (click, rock, bossa, funk). Patterns are a few bytes of step data, so 32 fit in the flash
  ([ADR 0004](../adrs/0004-synthesized-drums.md)).
- **"A" alone leaves the sub menu.** One way back from everywhere.
- **Hold "A", then touch the pad.** "A" + pad is a chord, not a sequence. A sequence (touch "A", let go, touch the
  pad) would conflict with "A" alone going back.
- **A sub menu closes after 10 s without a touch.** You never stay in a sub menu by mistake. A choice takes effect
  when you touch the pad, so the timeout loses nothing.
- **In a sub menu, pad 5 is choice 5, not play / stop.** Each category gets all 8 choices. Touching a groove starts
  it. You stop at the main level.
- **The 8 metronome rhythms of A + 1 are fixed** (see the table). The meter comes from the rhythm: pad 3 is 3/4,
  pad 4 is 6/8, the others are 4/4. No separate meter setting.
- **The 24 grooves of A + 2 to A + 4 are fixed** (see the table). The drum engine needs more for them: a 12- or
  24-step grid for triplets, 6/8 and 12/8 (today 16 steps), and new voices for latin (clave, rim, conga, cowbell,
  shaker; today wood, wood high, kick, snare, hi-hat).
- **A + 5 mutes by role: low, backbeat, time, percussion** (see the table). The latin grooves use other
  instruments, so a role keeps one pad for all grooves. The mute is for all grooves.
- **A + 6 sets the swing from 50 % to 75 % with the dial.** It swings the groove's smallest straight note and is
  one setting for all grooves. Triplet grooves ignore it.
- **One dial for swing and tempo: 1 step slow, 5 steps fast.** 1 % or 1 BPM a pad step, 5 % or 5 BPM when the
  finger moves in less than 80 ms. Fine-tuning and big jumps with one gesture.
- **Tempo with a pad dial or a shake (A + 7).** This replaces tap tempo on pads 6 / 8 and the 7 + 6 / 7 + 8
  combinations. It also changes "no gyro for the tempo": the shake uses the accelerometer peaks, not the tilt.
- **Shake with pad 7 held, or at any time in A + 7.** A shake never changes the tempo by mistake, because it needs
  pad 7 held or the tempo sub menu open. 2 shakes set a tempo, the last 4 are averaged, 2 s without a shake starts
  a new sequence.
- **A groove change restarts at beat 1.** The current groove stops at once and the new one starts from beat 1.
  You hear the new groove without delay, and it always starts on the downbeat.
- **Tempo range 40–240 BPM.** The dial and the shake stop at the ends.
- **The Orba starts with all its last settings.** Tempo, the playing category (pad 1–4), the selected choice in
  each of the 4 groove sub menus, swing, mute and vibration, in one record. This needs our firmware to write flash
  while it runs. How we store it gets its own ADR. The facts so far:
  - Never the W25Q40: it holds the stock RAM code, and the DFU backup does not cover it.
  - The F730 is specified for 64 KB: four 16 KB sectors. The last one (0x0800C000) would hold the settings, so the
    code gets 48 KB (today about 6 KB). Restoring `stock_flash64.bin` writes this sector back to stock.
  - A sector takes about 10,000 erases. Append small records and erase only when the sector is full.
  - The CPU stalls while it erases a sector (hundreds of ms). That would break the audio, so erase only while the
    beat is stopped.
  - The flash write touches only FLASH_CR and the sector, never FLASH_OPTCR (option bytes).
- **Vibration moves from "A" to A + 8, with a strength.** On / off if the strength does not work.
- **Vibration adds to the sound.** The sound keeps playing with the motor on. Volume down to zero gives silent
  practice.
- **Every beat gets the same pulse.** A stronger downbeat pulse would be too hard to feel apart from the others.
- **The downbeat flashes in another color.** The eye can tell colors apart, which the vibration cannot do.
- **Colors for now: white beats, orange downbeat, one color per sub menu** (see the table). We change them after
  we see them on the Orba.
- **Pads 6 and 8 have no function at the main level yet.** We find uses for them later.

## Open questions

1. The center "A" is probably not a mechanical button. The stock firmware makes a fourth button from a sensor value
   with hysteresis (`0x42`/`0x4B`, see [hardware.md](../../hardware/hardware.md)), most likely a CapSense center
   electrode. "A" + pad needs two touches at the same time. We confirm both when we read the pads.
