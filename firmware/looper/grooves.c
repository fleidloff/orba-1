#include "grooves.h"

#define K 0
#define S 1
#define H 2
#define O 3
#define C 6
#define SH 6 /* lofi: the shaker (looper PRD 0009) */
#define CG 4 /* the low conga */
#define R 5  /* the rimshot */
#define RD 7 /* the ride */

/* Proposals, set by ear in M2. Drums: kick, snare, closed hi-hat, open hi-hat, low tom, high tom, clap, crash. */
const struct groove grooves[2 * GROOVES] = {
    {16, 16, 0, 0, /* basic rock */
     {[K] = "X.......X.x.....", [S] = "....X.......X...", [H] = "X.x.x.x.X.x.x.x."}, "SsTL", 0, 0},
    {16, 16, 0, 0, /* four on the floor */
     {[K] = "X...X...X...X...", [C] = "....X.......X...", [H] = ".o.o.o.o.o.o.o.o", [O] = "..x...x...x...x."},
     "cccC", 0, 0},
    {32, 16, 0, 2, /* hip-hop, laid back: the 16ths swing */
     {[K] = "X.....x...X.....X.x.......X..x..", [S] = "....X..o....X.......X.......X..o",
      [H] = "x.x.x.x.x.x.x.x.x.x.x.x.x.x.xox."},
     "Ss.S", 0, 0},
    {32, 16, 0, 0, /* half-time */
     {[K] = "X.........x.....X.....x...x.....", [S] = "........X...............X.......",
      [H] = "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x."},
     "ttLL", 0, 0},
    {32, 16, 0, 0, /* breakbeat */
     {[K] = "X.X.......XX......X.......X.....", [S] = "....X..o.o..X..o.o..X..o.o..X...",
      [H] = "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x."},
     "sStS", 0, 0},
    {16, 16, 0, 0, /* chiptune march, fast hats */
     {[K] = "X.......X.......", [S] = "....X..x....X.xx", [H] = "XoxoXoxoXoxoXoxo"}, "SSSS", 0, 0},
    {16, 16, 4, 0, /* shuffle: the 8ths swing (a triplet) */
     {[K] = "X.....x.X.......", [S] = "....X.......X...", [H] = "X.x.X.x.X.x.X.x."}, "S.tL", 0, 0},
    {12, 12, 0, 0, /* waltz, 3/4 */
     {[K] = "X...........", [S] = "....x...x...", [H] = "X.x.o.x.o.x."}, "sstl", 0, 0},

    /* Looper PRD 0007: lofi, all laid back (proposals, set by ear). Drums: kick, snare, closed hi-hat, open hi-hat,
     * low conga, rimshot, shaker, ride (looper PRD 0009). A fill letter is the drum of the same number (t: rimshot, l:
     * conga). */
    {32, 16, 0, 2, /* boom bap, lazy */
     {[K] = "X.......x.X.......X.....x.......", [S] = "....X.......X.......X.......X..o",
      [H] = "x.x.x.x.x.xox.x.x.x.x.x.x.x.xox."},
     "tl.l", 1, 0},
    {16, 16, 4, 0, /* jazzy: the ride in swung 8ths, a soft kick */
     {[K] = "x.......o.x.....", [RD] = "X...x.x.X...x.x.", [R] = "....x.......x..."}, "..tl", 0, 0},
    {32, 16, 0, 2, /* half-time, slow and heavy */
     {[K] = "X.........x.....X.....x...x.....", [S] = "........X...............X.......",
      [H] = "x...x...x...x...x...x...x...x..."},
     "t.lL", 2, 0},
    {16, 16, 0, 2, /* chillhop: shaker 16ths, rimshot */
     {[K] = "X.......x.x.....", [R] = "....X.......X...", [SH] = "xoxoxoxoxoxoxoxo"}, "tltl", 1, 0},
    {32, 16, 0, 1, /* bossa: a rimshot clave, the low conga */
     {[K] = "X..x....X..x....X..x....X..x....", [R] = "X..X...X..X.....X..X...X..X.....",
      [CG] = "......x.......x.......x.......x.", [SH] = "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x."},
     "llLl", 0, 0},
    {32, 16, 0, 2, /* drunk: hats and snare late by uneven amounts */
     {[K] = "X.....x...x.....X.......x.x.....", [S] = "....X.......X.......X.......X...",
      [H] = "x.xox.x.x.x.xox.x.x.x.x.x.xox.x."},
     ".tlt", 1, "0201120201021012"},
    {16, 16, 0, 2, /* sparse: kick and rimshot only */
     {[K] = "X.........X.....", [R] = "....X.......X..."}, "...t", 1, 0},
    {12, 12, 0, 2, /* slow waltz, 3/4 */
     {[K] = "X...........", [R] = "....x...x...", [RD] = "X...x...x..."}, "..tl", 0, 0},
};

static int vel_of(char c)
{
    return c == 'X' ? 108 : c == 'x' ? 82 : c == 'o' ? 48 : 0;
}

int groove_hits(int g, int t, int fill, uint8_t drum[8], uint8_t vel[8])
{
    const struct groove *gr = &grooves[g];
    int s = t / GROOVE_TICK, late = (s % 2 ? gr->swing16 : 0) + (s % 4 == 2 ? gr->swing8 : 0), n = 0;
    if (t < 0)
        return 0;
    if (!fill && (gr->snare || gr->drunk)) { /* lofi: a drum of its own may come later */
        for (int d = 0; d < 8; d++) {
            int v = gr->line[d] && s < gr->steps ? vel_of(gr->line[d][s]) : 0;
            int x = late + (d == S || d == R ? gr->snare : 0) + (gr->drunk && (d == S || d == H) ? gr->drunk[s % 16] - '0' : 0);
            if (v && t % GROOVE_TICK == (x < GROOVE_TICK ? x : GROOVE_TICK - 1)) {
                drum[n] = (uint8_t)d;
                vel[n++] = (uint8_t)v;
            }
        }
        return n;
    }
    if (t % GROOVE_TICK != late)
        return 0;
    if (fill) {
        static const char letters[] = "ksholtcx";
        char c = s < 4 ? gr->fill[s] : '.';
        for (int d = 0; d < 8 && c != '.'; d++)
            if (c == letters[d] || c == letters[d] - 32) {
                drum[0] = (uint8_t)d;
                vel[0] = (uint8_t)(c == letters[d] ? 82 : 108);
                return 1;
            }
        return 0;
    }
    for (int d = 0; d < 8; d++) {
        int v = gr->line[d] && s < gr->steps ? vel_of(gr->line[d][s]) : 0;
        if (v) {
            drum[n] = (uint8_t)d;
            vel[n++] = (uint8_t)v;
        }
    }
    return n;
}
