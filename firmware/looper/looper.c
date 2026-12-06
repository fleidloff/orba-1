#include "looper.h"

#include <stddef.h>

#include "grooves.h"

/* What the press of "A" did before its release: taken back if it turns into a hold. START and EMPTY act only at the
 * release. */
enum { T_NONE, T_ARM, T_CLOSE, T_DUB, T_UNDUB, T_START, T_EMPTY };
enum { A_IDLE, A_WAITS, A_CANCELLED };

struct looper lp;
static int all_off, undo_sound, clear_sound, switched;
static struct {
    float pos0;
    uint32_t t0;
    int last, gtick;
} before_close;

static int ifloor(float x)
{
    int i = (int)x;
    return (float)i > x ? i - 1 : i;
}

static int iround(float x)
{
    return ifloor(x + 0.5f);
}

int looper_lofi(void)
{
    return lp.pattern >= LOOPER_PATTERNS / 2;
}

/* Groove g (1..8) of the current pattern's world. */
static const struct groove *groove_of(int g)
{
    return &grooves[g - 1 + (looper_lofi() ? GROOVES : 0)];
}

static float step_ms(void)
{
    return 15000.0f / lp.bpm;
}

float looper_pos(uint32_t now)
{
    return lp.pos0 + (float)(int32_t)(now - lp.t0) / step_ms();
}

static void anchor(float pos, uint32_t now)
{
    lp.pos0 = pos;
    lp.t0 = now;
}

static void empty(void)
{
    lp.state = LOOP_EMPTY;
    lp.d.length = lp.d.layers = lp.d.count = lp.d.groove = 0;
    lp.groove_next = 0;
    lp.started = lp.confirmed = lp.extend = 0;
    lp.changes++;
    all_off = 1;
}

void looper_init(float bpm)
{
    lp = (struct looper){.bpm = bpm, .next = -1, .pad_ms = 0u - LOOPER_ALONE_MS};
    all_off = undo_sound = clear_sound = switched = 0;
    bank.format = 0;
    bank.current = 0;
    for (int k = 0; k < LOOPER_PATTERNS; k++)
        bank.p[k] = (struct pattern){0};
}

void looper_tempo(float bpm, uint32_t now)
{
    float p = looper_pos(now);
    lp.bpm = bpm;
    anchor(p, now);
}

int looper_beats(int n)
{
    if (n < 1)
        n = 1;
    if (n % 3 == 0 && n <= 48) /* a whole number of 3/4 bars, at most 16 */
        return n;
    n = (n + 3) / 4 * 4;
    return n > LOOPER_MAX_BEATS ? LOOPER_MAX_BEATS : n;
}

static void begin_layer(void)
{
    if (lp.d.layers < LOOPER_LAYERS) /* past 64 layers an overdub joins the last one */
        lp.d.layer_start[lp.d.layers++] = lp.d.count;
}

static void end_layer(void)
{
    if (lp.d.layers > 0 && lp.d.count == lp.d.layer_start[lp.d.layers - 1])
        lp.d.layers--;
}

static void drop_layer(void)
{
    if (lp.d.layers > 0)
        lp.d.count = lp.d.layer_start[--lp.d.layers];
    lp.changes++;
    all_off = 1;
}

/* From the start of a pass: the playback, the groove, the fills. */
static void restart(uint32_t now)
{
    anchor(0, now);
    lp.last = lp.gtick = -1;
    lp.pass = lp.crash = 0;
}

/* Looper PRD 0008: a free groove goes on in the take, on its own clock, in place of the click. */
static void arm(uint32_t now)
{
    if (lp.d.groove) {
        lp.last = ifloor(looper_pos(now));
    } else {
        empty();
        restart(now);
    }
    lp.state = LOOP_FIRST;
    begin_layer();
}

/* The take goes; a groove left plays on free, or the pattern is empty. */
static void unarm(void)
{
    if (!lp.d.groove) {
        empty();
        return;
    }
    lp.d.layers = lp.d.count = 0;
    lp.state = LOOP_PLAY;
    lp.started = lp.confirmed = lp.extend = 0;
    lp.changes++;
    all_off = 1;
}

/* The tap that closes the first take: whole beats (a tap up to a 16th late counts for the beat before), then whole
 * bars. Recording goes on to the end of the loop. A note on the last 16th rounds to step 0 of the next pass. The
 * length comes from the time of the tap, the rest from now (looper PRD 0012: "A" acts after its strike). */
static void close_take(uint32_t tap, uint32_t now)
{
    float pos = looper_pos(now), b = looper_pos(tap) / 4 - 0.25f;
    int n = ifloor(b);
    if ((float)n < b)
        n++;
    int len = 4 * looper_beats(n);
    before_close.pos0 = lp.pos0;
    before_close.t0 = lp.t0;
    before_close.last = lp.last;
    before_close.gtick = lp.gtick;
    lp.d.length = (uint16_t)len;
    lp.pass = lp.crash = 0;
    for (int i = 0; i < lp.d.count; i++)
        if (lp.d.notes[i].step >= len) {
            lp.d.notes[i].step = (uint16_t)(lp.d.notes[i].step % len);
            lp.d.notes[i].skip = 1;
        }
    if (pos >= (float)len) { /* the tap came after the end: the second pass starts now */
        anchor(pos - (float)len, now);
        lp.last = -1;
        lp.gtick = ifloor((pos - (float)len) * GROOVE_TICK); /* the groove went on in the take */
        lp.extend = 0;
        lp.state = LOOP_PLAY;
    } else {
        lp.last = ifloor(pos);
        lp.gtick = ifloor(pos * GROOVE_TICK);
        lp.extend = 1;
        lp.state = LOOP_OVERDUB;
    }
    lp.changes++;
}

static void reopen(void)
{
    int len = lp.d.length;
    for (int i = 0; i < lp.d.count; i++)
        if (lp.d.notes[i].skip) {
            lp.d.notes[i].step = (uint16_t)(lp.d.notes[i].step + len);
            lp.d.notes[i].skip = 0;
        }
    lp.d.length = 0;
    lp.extend = 0;
    lp.state = LOOP_FIRST;
    lp.pos0 = before_close.pos0;
    lp.t0 = before_close.t0;
    lp.last = before_close.last;
    lp.gtick = before_close.gtick;
    all_off = 1;
}

static void stop(uint32_t tap, uint32_t now)
{
    if (lp.state == LOOP_EMPTY)
        return;
    if (lp.state == LOOP_FIRST) {
        if (!lp.started) {
            unarm();
            if (lp.state != LOOP_EMPTY)
                lp.state = LOOP_STOP;
            return;
        }
        close_take(tap, now);
    }
    if (lp.state == LOOP_OVERDUB)
        end_layer();
    lp.extend = 0;
    if (lp.d.layers == 0 && !lp.d.groove) {
        empty();
        return;
    }
    lp.state = LOOP_STOP;
    all_off = 1;
}

/* Looper PRD 0008: instrument inst out of the pattern, in all its layers; drums with the knocks and the groove. The
 * first take goes as a whole. A layer left with no notes goes, but not the overdub that runs. */
static void clear_inst(int inst, uint32_t now)
{
    if (lp.state == LOOP_EMPTY)
        return;
    if (inst == INST_DRUMS && lp.state == LOOP_FIRST)
        lp.d.groove = 0;
    if (lp.state == LOOP_FIRST) {
        unarm();
        undo_sound = 1;
        return;
    }
    for (int i = 0; i < lp.d.count; i++) /* a held note ends here: its index changes */
        if (!lp.d.notes[i].len)
            looper_off(i, now);
    int n = 0, layers = 0, gone = inst == INST_DRUMS && (lp.d.groove || lp.groove_next);
    for (int l = 0; l < lp.d.layers; l++) {
        int from = lp.d.layer_start[l], to = l + 1 < lp.d.layers ? lp.d.layer_start[l + 1] : lp.d.count, start = n;
        for (int i = from; i < to; i++) {
            if ((lp.d.notes[i].inst & 3) == inst)
                gone = 1;
            else
                lp.d.notes[n++] = lp.d.notes[i];
        }
        if (n > start || (l == lp.d.layers - 1 && lp.state == LOOP_OVERDUB))
            lp.d.layer_start[layers++] = (uint16_t)start;
    }
    if (!gone)
        return;
    lp.d.count = (uint16_t)n;
    lp.d.layers = (uint16_t)layers;
    if (inst == INST_DRUMS)
        lp.d.groove = lp.groove_next = 0;
    undo_sound = 1;
    lp.changes++;
    all_off = 1;
    if (!n && !lp.d.groove)
        empty();
}

static void take_back(void)
{
    switch (lp.tentative) {
    case T_ARM:
        unarm();
        break;
    case T_CLOSE:
        reopen();
        break;
    case T_DUB:
        drop_layer();
        lp.state = LOOP_PLAY;
        break;
    default: /* UNDUB: the overdub goes on; START, EMPTY: nothing happened yet */
        break;
    }
    lp.tentative = T_NONE;
}

int looper_a_strike(uint32_t now)
{
    uint32_t gap = now - lp.pad_ms;
    lp.a_tap = now;
    lp.a_wait = gap < LOOPER_ALONE_MS ? A_CANCELLED : A_WAITS;
    return lp.a_wait == A_CANCELLED ? (int)gap + 1 : 0;
}

int looper_pad_strike(uint32_t now)
{
    lp.pad_ms = now;
    if (lp.a_wait != A_WAITS || now - lp.a_tap >= LOOPER_ALONE_MS)
        return 0;
    lp.a_wait = A_CANCELLED;
    return (int)(now - lp.a_tap) + 1;
}

int looper_a_due(uint32_t now, int lift)
{
    int due = lp.a_wait == A_WAITS && (lift || now - lp.a_tap >= LOOPER_ALONE_MS);
    if (due || lift)
        lp.a_wait = A_IDLE;
    return due;
}

void looper_a_down(uint32_t tap, uint32_t now)
{
    lp.a_down = 1;
    lp.a_held = 0;
    lp.a_ms = tap;
    lp.a_second = lp.a_up_ms != 0 && tap - lp.a_up_ms < LOOPER_DOUBLE_MS;
    lp.a_up_ms = 0;
    lp.tentative = T_NONE;
    if (lp.a_second) {
        stop(tap, now);
        return;
    }
    switch (lp.state) {
    case LOOP_EMPTY:
        arm(now);
        lp.tentative = T_ARM;
        break;
    case LOOP_FIRST:
        if (lp.started) {
            close_take(tap, now);
            lp.tentative = T_CLOSE;
        } else {
            lp.tentative = T_EMPTY;
        }
        break;
    case LOOP_PLAY:
        if (!lp.d.length) { /* a free groove: the first take */
            arm(now);
            lp.tentative = T_ARM;
            break;
        }
        begin_layer();
        lp.state = LOOP_OVERDUB;
        lp.changes++;
        lp.tentative = T_DUB;
        break;
    case LOOP_OVERDUB:
        lp.mark = lp.d.count;
        lp.tentative = T_UNDUB;
        break;
    default:
        lp.tentative = T_START;
    }
}

void looper_a_up(uint32_t now, int menu, int inst)
{
    uint32_t held = now - lp.a_ms;
    lp.a_down = 0;
    lp.a_up_ms = 0;
    if (lp.a_held || held >= LOOPER_HOLD_MS) {
        if (!lp.a_held && !lp.a_second)
            take_back();
        lp.a_held = 1;
        if (!menu && held >= LOOPER_UNDO_MS) {
            if (lp.a_second) {
                empty();
                clear_sound = 1;
            } else {
                clear_inst(inst, now);
            }
        }
        return;
    }
    if (lp.a_second)
        return; /* the stop came with the press */
    switch (lp.tentative) {
    case T_ARM:
        lp.confirmed = 1;
        break;
    case T_EMPTY:
        unarm();
        break;
    case T_UNDUB: /* the notes after the press are not part of the overdub */
        lp.d.count = (uint16_t)lp.mark;
        end_layer();
        lp.state = LOOP_PLAY;
        lp.changes++;
        break;
    case T_START:
        lp.state = LOOP_PLAY;
        restart(now);
        break;
    default:
        break;
    }
    lp.tentative = T_NONE;
    lp.a_up_ms = now ? now : 1;
}

int looper_recording(void)
{
    return lp.state == LOOP_FIRST || lp.state == LOOP_OVERDUB;
}

int looper_on(int inst, int sound, int pitch, int vel, int pad, uint32_t now)
{
    if (!looper_recording() || lp.d.count >= LOOPER_NOTES || lp.d.count + lp.others >= LOOPER_BANK_NOTES)
        return -1;
    float pos = looper_pos(now);
    if (lp.state == LOOP_FIRST && !lp.started) {
        /* The click at or before the note (up to a 16th early: the next); with a groove, its start, so it goes on. */
        int unit = lp.d.groove ? groove_of(lp.d.groove)->steps : 4, k = ifloor((pos + 1) / (float)unit);
        k = k < 0 ? 0 : k;
        anchor(pos - (float)(unit * k), now);
        lp.last -= unit * k;
        lp.gtick -= GROOVE_TICK * unit * k;
        pos = looper_pos(now);
        lp.started = 1;
    }
    int step = iround(pos), skip = 0, len = lp.d.length;
    step = step < 0 ? 0 : step;
    if (len) {
        skip = step > lp.last; /* the playback has not passed it yet in this pass: it sounded live */
        step %= len;
    }
    int i = lp.d.count++;
    lp.d.notes[i] = (struct lnote){(uint16_t)step, (uint8_t)(inst == INST_DRUMS), (uint8_t)(inst | (sound & 7) << 2),
                                   (uint8_t)pitch, (uint8_t)vel, (uint8_t)pad, (uint8_t)skip};
    lp.changes++;
    return i;
}

void looper_off(int i, uint32_t now)
{
    if (i < 0 || i >= lp.d.count || lp.d.notes[i].len)
        return;
    struct lnote *n = &lp.d.notes[i];
    float d = looper_pos(now) - (float)n->step;
    int len = lp.d.length;
    if (len)
        while (d < -0.5f)
            d += (float)len;
    int k = iround(d), top = len ? len - 1 : 255;
    n->len = (uint8_t)(k < 1 ? 1 : k > top ? top : k > 255 ? 255 : k);
    lp.changes++;
}

/* An entry after note i: a second change in the same 16th replaces the first. */
void looper_press(int i, int step, uint32_t now)
{
    if (i < 0 || i >= lp.d.count || lp.d.notes[i].len || !looper_recording())
        return;
    const struct lnote *n = &lp.d.notes[i];
    int at = iround(looper_pos(now)), skip = 0, len = lp.d.length;
    at = at < 0 ? 0 : at;
    if (len) {
        skip = at > lp.last;
        at %= len;
    }
    uint8_t inst = (uint8_t)(n->inst | LOOPER_PRESS);
    for (int k = lp.d.count - 1; k > i; k--) {
        struct lnote *e = &lp.d.notes[k];
        if (e->inst == inst && e->pitch == n->pitch && e->step == at) {
            e->vel = (uint8_t)(int8_t)step;
            lp.changes++;
            return;
        }
    }
    if (lp.d.count >= LOOPER_NOTES || lp.d.count + lp.others >= LOOPER_BANK_NOTES)
        return;
    lp.d.notes[lp.d.count++] =
        (struct lnote){(uint16_t)at, 1, inst, n->pitch, (uint8_t)(int8_t)step, n->pad, (uint8_t)skip};
    lp.changes++;
}

static int emit(struct lev *out, int k, int max, struct lev e)
{
    if (k < max)
        out[k++] = e;
    return k;
}

/* Step m of the loop: the ends first, then the starts and the presses (a press entry follows its note). A note
 * recorded ahead in this pass skips its start, and its end too; a press entry its press. */
static int play_step(int m, struct lev *out, int k, int max)
{
    int len = lp.d.length;
    for (int i = 0; i < lp.d.count; i++) {
        struct lnote *n = &lp.d.notes[i];
        int inst = n->inst & 3;
        if (inst == INST_DRUMS || n->inst & LOOPER_PRESS || !n->len || (n->step + n->len) % len != m)
            continue;
        if (n->skip == 2)
            n->skip = 0;
        else
            k = emit(out, k, max, (struct lev){LEV_OFF, (uint8_t)inst, n->pitch, 0, 0});
    }
    for (int i = 0; i < lp.d.count; i++) {
        struct lnote *n = &lp.d.notes[i];
        int inst = n->inst & 3;
        if (n->step != m)
            continue;
        int press = n->inst & LOOPER_PRESS;
        if (n->skip == 1)
            n->skip = inst == INST_DRUMS || press ? 0 : 2;
        else
            k = emit(out, k, max,
                     (struct lev){press ? LEV_PRESS : LEV_ON, (uint8_t)inst, n->pitch, n->vel, (uint8_t)(n->inst >> 2 & 7)});
    }
    return k;
}

/* The bar of the loop (12 for a 3/4 loop), or of the groove with no loop length. */
static int bar_steps(void)
{
    if (lp.d.length)
        return lp.d.length % 16 ? 12 : 16;
    int g = lp.d.groove ? lp.d.groove : lp.groove_next;
    return g ? groove_of(g)->bar : 16;
}

/* The groove ticks after gtick up to t_end, from the start of this pass: the groove, in the last beat of the loop
 * its fill (a loop of 1 bar: every 4th pass), and a crash on beat 1 after a fill. */
static int groove_to(int t_end, struct lev *out, int k, int max)
{
    int len = lp.d.length, fill = len > 16 || lp.pass % 4 == 3, from = 6 * (len - 4);
    while (lp.gtick < t_end) {
        int t = ++lp.gtick;
        if (lp.groove_next && t % (GROOVE_TICK * bar_steps()) == 0) {
            lp.d.groove = (uint16_t)lp.groove_next;
            lp.groove_next = 0;
            lp.changes++;
        }
        if (!lp.d.groove || t < 0)
            continue;
        int g = lp.d.groove - 1 + (looper_lofi() ? GROOVES : 0), n;
        uint8_t drum[9], vel[9];
        if (len && fill && t >= from)
            n = groove_hits(g, t - from, 1, drum, vel);
        else
            n = groove_hits(g, t % (GROOVE_TICK * grooves[g].steps), 0, drum, vel);
        if (t == 0 && lp.crash) {
            drum[n] = 7;
            vel[n++] = 108;
        }
        for (int i = 0; i < n; i++)
            k = emit(out, k, max, (struct lev){LEV_ON, INST_DRUMS, drum[i], vel[i], 0});
    }
    return k;
}

void looper_groove(int g, uint32_t now)
{
    if (g == lp.d.groove || g == lp.groove_next) { /* off */
        lp.d.groove = 0;
        lp.groove_next = 0;
        lp.changes++;
        if (lp.state != LOOP_FIRST && lp.d.layers == 0)
            empty();
        return;
    }
    lp.changes++;
    if (lp.state == LOOP_PLAY || lp.state == LOOP_OVERDUB) {
        lp.groove_next = g;
        return;
    }
    lp.d.groove = (uint16_t)g;
    lp.groove_next = 0;
    if (lp.state == LOOP_EMPTY) { /* looper PRD 0008: a free groove, playing at once; the next take sets the length */
        lp.state = LOOP_PLAY;
        restart(now);
    }
}

int looper_groove_shown(void)
{
    return lp.groove_next ? lp.groove_next : lp.d.groove;
}

static void switch_to(int k, uint32_t now);

/* Looper PRD 0008: a free groove (no loop length) from its first beat, again after its last 16th; a new groove, or
 * the next pattern, at the end of a bar, the new groove from its first beat. */
static int free_groove(uint32_t now, struct lev *out, int k, int max)
{
    for (int end = ifloor(looper_pos(now) * GROOVE_TICK); lp.gtick < end;) {
        int t = lp.gtick + 1, bar = t % (GROOVE_TICK * bar_steps()) == 0;
        if (bar && lp.next >= 0) {
            uint32_t at = lp.t0 + (uint32_t)iround(((float)t / GROOVE_TICK - lp.pos0) * step_ms());
            switch_to(lp.next, at);
            k = emit(out, k, max, (struct lev){LEV_ALL_OFF, 0, 0, 0, 0});
            k = emit(out, k, max, (struct lev){LEV_SWITCH, 0, 0, 0, 0});
            all_off = switched = 0;
            if (lp.state == LOOP_STOP) {
                lp.state = LOOP_PLAY;
                restart(at);
            }
            return k;
        }
        if ((bar && lp.groove_next) || t % (GROOVE_TICK * groove_of(lp.d.groove)->steps) == 0) {
            if (lp.groove_next) {
                lp.d.groove = (uint16_t)lp.groove_next;
                lp.groove_next = 0;
                lp.changes++;
            }
            lp.pos0 -= (float)(t / GROOVE_TICK);
            lp.gtick -= t;
            end -= t;
            k = emit(out, k, max, (struct lev){LEV_START, 0, 0, 0, 0});
        }
        k = groove_to(lp.gtick + 1, out, k, max);
    }
    return k;
}

int looper_tick(uint32_t now, struct lev *out, int max)
{
    int k = 0;
    if (lp.next >= 0 && (lp.state == LOOP_STOP || lp.state == LOOP_EMPTY))
        switch_to(lp.next, now);
    if (all_off) {
        k = emit(out, k, max, (struct lev){LEV_ALL_OFF, 0, 0, 0, 0});
        all_off = 0;
    }
    if (switched) {
        k = emit(out, k, max, (struct lev){LEV_SWITCH, 0, 0, 0, 0});
        switched = 0;
    }
    if (undo_sound) {
        k = emit(out, k, max, (struct lev){LEV_UNDO, 0, 0, 0, 0});
        undo_sound = 0;
    }
    if (clear_sound) {
        k = emit(out, k, max, (struct lev){LEV_CLEAR, 0, 0, 0, 0});
        clear_sound = 0;
    }
    if (lp.a_down && !lp.a_held && now - lp.a_ms >= LOOPER_HOLD_MS) {
        lp.a_held = 1;
        if (!lp.a_second)
            take_back();
    }
    if ((lp.state == LOOP_PLAY || lp.state == LOOP_STOP) && lp.d.layers == 0 && !lp.d.groove)
        empty(); /* an overdub that ended empty on a loop of only a groove that was turned off */
    float pos = looper_pos(now);
    if (lp.state == LOOP_FIRST) {
        if (lp.started && pos >= (float)(4 * LOOPER_MAX_BEATS)) {
            close_take(now, now);
        } else {
            for (int cur = ifloor(pos); lp.last < cur;)
                if (++lp.last % 4 == 0 && lp.confirmed && !lp.d.groove)
                    k = emit(out, k, max, (struct lev){LEV_CLICK, 0, 0, 0, 0});
            return groove_to(ifloor(pos * GROOVE_TICK), out, k, max);
        }
    }
    if (lp.state == LOOP_PLAY && !lp.d.length)
        return free_groove(now, out, k, max);
    if (lp.state != LOOP_PLAY && lp.state != LOOP_OVERDUB)
        return k;
    int len = lp.d.length;
    /* Looper PRD 0007: in a lofi pattern every second 16th plays LOOPER_SWING ticks late. */
    float swing = looper_lofi() ? (float)LOOPER_SWING / GROOVE_TICK : 0;
    for (float pos = looper_pos(now);;) {
        int s = lp.last + 1;
        if ((float)s + (s % 2 ? swing : 0) > pos)
            break;
        lp.last = s;
        if (s >= len) { /* the next pass */
            k = groove_to(GROOVE_TICK * len - 1, out, k, max);
            if (lp.next >= 0 && !lp.extend) { /* the next pattern, on its beat 1 at its own tempo */
                uint32_t at = lp.t0 + (uint32_t)iround(((float)len - lp.pos0) * step_ms());
                switch_to(lp.next, at);
                k = emit(out, k, max, (struct lev){LEV_ALL_OFF, 0, 0, 0, 0});
                k = emit(out, k, max, (struct lev){LEV_SWITCH, 0, 0, 0, 0});
                all_off = switched = 0;
                if (lp.state == LOOP_EMPTY)
                    return k;
                lp.state = LOOP_PLAY;
                restart(at);
                if (!lp.d.length) /* a free groove: free_groove() plays it */
                    return k;
                len = lp.d.length;
                swing = looper_lofi() ? (float)LOOPER_SWING / GROOVE_TICK : 0;
                pos = looper_pos(now);
                continue;
            }
            lp.gtick -= GROOVE_TICK * len;
            lp.crash = lp.d.groove && (len > 16 || lp.pass % 4 == 3);
            lp.pass++;
            lp.pos0 -= (float)len;
            lp.last -= len;
            pos -= (float)len;
            s -= len;
            if (lp.extend) {
                lp.extend = 0;
                if (lp.state == LOOP_OVERDUB && lp.tentative != T_UNDUB)
                    lp.state = LOOP_PLAY; /* the first take ends */
            }
        }
        if (s == 0)
            k = emit(out, k, max, (struct lev){LEV_START, 0, 0, 0, 0});
        if (!lp.extend)
            k = play_step(s, out, k, max);
    }
    return groove_to(ifloor(looper_pos(now) * GROOVE_TICK), out, k, max);
}

/* A pattern's length, layers and notes; a bad one does not load. Fixes what a save in the middle of a pass left.
 * press: press entries may be in it (version 4). */
static int check(int length, int layers, int count, int groove, const uint16_t *starts, struct lnote *notes, int press)
{
    if (!length) /* empty, or a free groove (looper PRD 0008) */
        return !layers && !count && groove <= GROOVES;
    int ok = count <= LOOPER_NOTES && (layers >= 1 || groove) && layers <= LOOPER_LAYERS && groove <= GROOVES &&
             length % 4 == 0 && length >= 12 && length <= 4 * LOOPER_MAX_BEATS && (layers == 0 || starts[0] == 0);
    for (int i = 1; ok && i < layers; i++)
        ok = starts[i] >= starts[i - 1] && starts[i] <= count;
    for (int i = 0; ok && i < count; i++) {
        struct lnote *n = &notes[i];
        int pressed = press && n->inst & LOOPER_PRESS;
        ok = n->step < length && (n->inst & ~(pressed ? LOOPER_PRESS : 0)) < 32 && n->pitch < 128 && n->pad < 8 &&
             ((n->inst & 3) != INST_DRUMS || n->pitch < DRUMS) &&
             (!pressed || ((n->inst & 3) == INST_LEAD && (int8_t)n->vel >= -3 && (int8_t)n->vel <= 3));
        n->skip = 0;
        if (!n->len)
            n->len = 1;
    }
    return ok;
}

static int first_note(int k)
{
    int n = 0;
    for (int i = 0; i < k; i++)
        n += bank.p[i].count;
    return n;
}

/* The current pattern into the bank: the notes of the patterns after it move. A first take not closed is empty. */
static void pack(void)
{
    struct pattern *p = &bank.p[lp.pattern];
    int at = first_note(lp.pattern), old = p->count, c = lp.d.length ? lp.d.count : 0;
    int after = first_note(LOOPER_PATTERNS) - at - old;
    __builtin_memmove(&bank.notes[at + c], &bank.notes[at + old], (size_t)after * sizeof(struct lnote));
    __builtin_memcpy(&bank.notes[at], lp.d.notes, (size_t)c * sizeof(struct lnote));
    *p = (struct pattern){0};
    if (!lp.d.length && !lp.d.groove)
        return;
    *p = (struct pattern){lp.d.length, (uint16_t)(c ? lp.d.layers : 0), (uint16_t)c, lp.d.groove,
                          (uint16_t)(lp.bpm * 10.0f + 0.5f), lp.scale, lp.root, {0}};
    for (int i = 0; i < lp.d.layers; i++)
        p->layer_start[i] = lp.d.layer_start[i];
}

/* Pattern k out of the bank into lp.d, with its tempo, scale and root; an empty one keeps the ones in use. */
static void unpack(int k)
{
    struct pattern *p = &bank.p[k];
    lp.pattern = k;
    lp.others = first_note(LOOPER_PATTERNS) - p->count;
    lp.d.length = p->length;
    lp.d.layers = p->layers;
    lp.d.count = p->count;
    lp.d.groove = p->groove;
    for (int i = 0; i < p->layers; i++)
        lp.d.layer_start[i] = p->layer_start[i];
    __builtin_memcpy(lp.d.notes, &bank.notes[first_note(k)], (size_t)p->count * sizeof(struct lnote));
    for (int i = 0; i < p->count; i++)
        lp.d.notes[i].skip = 0;
    if (p->length || p->groove) {
        lp.bpm = (float)p->bpm10 / 10.0f;
        lp.scale = p->scale;
        lp.root = p->root;
    }
}

/* The switch itself: an overdub ends and stays, a held note ends here; the new pattern waits stopped (or empty). */
static void switch_to(int k, uint32_t now)
{
    for (int i = 0; i < lp.d.count; i++)
        if (!lp.d.notes[i].len)
            looper_off(i, now);
    if (lp.state == LOOP_OVERDUB)
        end_layer();
    int from_lofi = looper_lofi();
    pack();
    unpack(k);
    if (!lp.d.length && !lp.d.groove && looper_lofi() && !from_lofi) /* looper PRD 0007 */
        lp.bpm = LOOPER_LOFI_BPM;
    lp.next = -1;
    lp.groove_next = 0;
    lp.started = lp.confirmed = lp.extend = 0;
    lp.tentative = T_NONE;
    lp.state = lp.d.length || lp.d.groove ? LOOP_STOP : LOOP_EMPTY;
    lp.changes++;
    all_off = switched = 1;
}

void looper_pattern(int k, uint32_t now)
{
    lp.next = k == lp.pattern ? -1 : k;
    if (lp.next >= 0 && (lp.state == LOOP_STOP || lp.state == LOOP_EMPTY))
        switch_to(k, now);
}

int looper_pattern_used(int k)
{
    return k == lp.pattern ? lp.d.length || lp.d.groove : bank.p[k].length || bank.p[k].groove;
}

uint32_t looper_size(void)
{
    return (uint32_t)(offsetof(struct looper_data, notes) + lp.d.count * sizeof(struct lnote));
}

int looper_load(uint32_t size)
{
    struct looper_data *d = &lp.d;
    if (d->format == LOOPER_FORMAT_1) /* its notes have sound 1 (0 in the upper bits), its spare word no groove */
        d->groove = 0;
    int ok = (d->format == LOOPER_FORMAT || d->format == LOOPER_FORMAT_1) && size == looper_size() && d->length &&
             check(d->length, d->layers, d->count, d->groove, d->layer_start, d->notes, 0);
    lp.started = lp.confirmed = lp.extend = 0;
    lp.state = ok ? LOOP_STOP : LOOP_EMPTY;
    if (!ok)
        d->length = d->layers = d->count = d->groove = 0;
    lp.groove_next = 0;
    lp.pattern = 0;
    lp.next = -1;
    lp.others = 0;
    return ok;
}

uint32_t looper_bank_size(void)
{
    pack();
    int total = first_note(LOOPER_PATTERNS);
    bank.format = LOOPER_BANK; /* a bank with no press stays readable for a looper from before looper PRD 0014 */
    for (int i = 0; i < total; i++)
        if (bank.notes[i].inst & LOOPER_PRESS)
            bank.format = LOOPER_BANK4;
    bank.current = (uint16_t)lp.pattern;
    return (uint32_t)(offsetof(struct looper_bank, notes) + (uint32_t)total * sizeof(struct lnote));
}

int looper_bank_load(uint32_t size)
{
    int v4 = bank.format == LOOPER_BANK4, ok = (bank.format == LOOPER_BANK || v4) && bank.current < LOOPER_PATTERNS,
        total = 0;
    for (int k = 0; ok && k < LOOPER_PATTERNS; k++) {
        struct pattern *p = &bank.p[k];
        ok = p->count <= LOOPER_NOTES && total + p->count <= LOOPER_BANK_NOTES && p->scale < 8 &&
             ((!p->length && !p->groove) || (p->bpm10 >= 100 && p->bpm10 <= 3000));
        ok = ok && check(p->length, p->layers, p->count, p->groove, p->layer_start, &bank.notes[total], v4);
        total += p->count;
    }
    ok = ok && size == offsetof(struct looper_bank, notes) + (uint32_t)total * sizeof(struct lnote);
    if (!ok) {
        bank.current = 0;
        for (int k = 0; k < LOOPER_PATTERNS; k++)
            bank.p[k] = (struct pattern){0};
    }
    unpack(bank.current);
    lp.started = lp.confirmed = lp.extend = 0;
    lp.state = lp.d.length || lp.d.groove ? LOOP_STOP : LOOP_EMPTY;
    lp.groove_next = 0;
    lp.next = -1;
    return ok;
}
