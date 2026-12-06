# Looper ADR 0001: A tap on "A" acts at its press, a hold takes it back

- Status: proposed
- Related: [looper PRD 0001](../prds/0001-looper.md) (The loop, Options considered)

## Context

"A" is the only loop button, and it also opens the menus (held 400 ms) and undoes (released after 800 ms; 1.2 s since looper PRD 0006). The
looper knows that a press is a tap only at its release, about 100 ms after the press. A loop closed on beat 1, or
an overdub started on it, must play and record from the press. A hold must never change the loop.

## Decision

We act at the press of "A" and take the action back when the press turns into a hold (400 ms): the first take
closes, an overdub starts, an overdub ends (the notes after the press are dropped at the release). Two actions wait
for the release: a stopped loop plays from its start (a stopped loop has no beat to keep), and the click of a new
first take sounds from the first beat after the release (the take itself counts from the press). The second press
of a double tap stops at once; a hold of it is the clear.

## Options considered

- **Act at the press, take it back on a hold (chosen):** the loop is on the beat you press.
- **Act at the release, timed at the press:** a hold never touches the loop, but the loop learns of the tap 100 ms
  late, so the first notes of a closed loop play 100 ms late.
- **Act at the press, no take-back:** every menu hold would start an overdub or close a take.

## Consequences

- A menu hold while the loop plays starts an overdub for 0.4 s; nothing is recorded unless you play in that time.
- A menu hold in the first take closes the loop for 0.4 s; if the loop end is near, its first notes can sound.
- `looper.c` keeps the action of the press (`tentative`) and the state before a close, to take them back.
- Since [looper PRD 0012](../prds/0012-a-alone.md), "A" acts 60 ms after its press, when no pad was struck that
  close to it. The close still takes its length from the press. A loop closed after its end starts its second pass
  when "A" acts, so its first notes can sound up to 60 ms later than before.
