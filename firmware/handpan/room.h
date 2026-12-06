/* The room sound of PRD 0003 (M9) on the handpan and the hand drum (PRD 0018): a reverb (Freeverb style: 8 damped
 * combs, 4 allpasses). The mix sets its decay and level. Off: the send closes and the tail rings out. The main loop
 * calls room_set; the audio interrupt applies it at its next block. Delay lines tuned for 48 kHz. PRD 0018: the echo
 * on the dotted eighth went (Frederik), for flash (960 bytes) and RAM (36 KB).
 * Portable C: tools/render_room.c renders and checks it. */
#pragma once

void room_init(float rate);
void room_set(int on, float mix); /* mix 0..1: 0 dry, 1 an ambient wash */
void room_render(const float *restrict in, float *restrict out, int n); /* adds in and its room to out */
