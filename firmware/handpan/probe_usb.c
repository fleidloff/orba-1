/* PRD 0025 M2: the USB audio device alone. The host (phone, Mac) plays into "Orba"; the music goes to the speaker or
 * the headphones, without the instruments. Vol+ / Vol- set the volume (5 % steps, from 40 %); both held 2 s end the
 * run (or 30 minutes), then DFU, but only while a host has the Orba configured: on battery DFU would turn the Orba off and lose the
 * status. Lights: pad 1 dim white = USB power, no host yet; pad 1 amber = configured, pads 1-2 blue = the stream is
 * open, pads 1-3 green = music plays; pad 8 red for 1 s after a lost packet (underrun or overrun), pad 8 blinks red
 * when the end waits for a host. With no host (pad 1 not amber): pad 2 dim yellow = a USB-C source on the CC line
 * (PB1 above 0.2 V: 0.42 V default USB, 0.92 V 1.5 A, 1.68 V 3 A).
 * Status: debug[0] USB resets, [1] setups, [2] stalls, [3] the last stall (bmRequestType | bRequest << 8 | wValue
 * << 16), [4] packets, [5] frames, [6] underruns, [7] overruns, [8] music frames lost (incomplete isochronous OUT),
 * [9] feedback frames not asked for, [10] feedback sent, [11] the last feedback (10.14), [12] fill min, [13] fill
 * max, [14] host volume (1/256 dB), [15] mute, [16] USB interrupt max cycles, [17] stream opened, [18] USB starts
 * (each time USB power came), [19] USB power now.
 * Log: kind 0 each second (a packets, b frames, c fill in 1/256 frames), kind 1 each setup request (a and b its 8
 * bytes, c the answer: bytes, or -1 for a stall), kind 2 when the USB power lines change (PA9, PC2, PC3, PD2, PB9, or
 * a source on the CC line). Each record ends with the CC line (PB1, mV) and the pins. */
#include "ambience.h"
#include "audio.h"
#include "bass.h"
#include "board.h"
#include "drums.h"
#include "handpan.h"
#include "leds.h"
#include "power.h"
#include "rainstick.h"
#include "room.h"
#include "uac.h"
#include "usb.h"

struct rec {
    uint32_t ms, kind, a, b, c, feedback, underruns, overruns, out_lost, in_lost, fb_sent;
    int32_t volume;
    uint32_t flags; /* configured, open, playing, headphones, USB power */
    uint32_t cc_mv, pins; /* PB1; pins: PA9, PC2, PC3, PD2, PB9 high */
};

static uint32_t cc_mv(void)
{
    return power_adc(9) * 3300u / 4095u;
}

static uint32_t pins(void)
{
    return (GPIO_IDR(GPIOA) >> 9 & 1u) | (GPIO_IDR(GPIOC) >> 2 & 1u) << 1 | (GPIO_IDR(GPIOC) >> 3 & 1u) << 2 |
           (GPIO_IDR(GPIOD) >> 2 & 1u) << 3 | (GPIO_IDR(GPIOB) >> 9 & 1u) << 4;
}

#define SEEN 64u
static struct {
    uint32_t ms, w0, w1;
    int32_t result;
} seen[SEEN];
static volatile uint32_t seen_head, seen_tail;

void usb_setup_seen(const uint8_t *s, int result)
{
    uint32_t h = seen_head;
    if (h - seen_tail >= SEEN)
        return;
    seen[h % SEEN].ms = millis();
    seen[h % SEEN].w0 = (uint32_t)(s[0] | s[1] << 8 | s[2] << 16 | s[3] << 24);
    seen[h % SEEN].w1 = (uint32_t)(s[4] | s[5] << 8 | s[6] << 16 | s[7] << 24);
    seen[h % SEEN].result = result;
    seen_head = h + 1;
}

static struct rec now_rec(uint32_t ms, uint32_t kind, uint32_t a, uint32_t b, uint32_t c)
{
    return (struct rec){ms,          kind,         a,           b,           c,          uac.feedback, uac.underruns,
                        uac.overruns, usb.out_lost, usb.in_lost, usb.fb_sent, uac.volume,
                        (uint32_t)(usb.configured | usb.alt << 1 | uac.playing << 2 | audio_headphones() << 3 |
                                   usb.vbus << 4),
                        cc_mv(),     pins()};
}

static void status(void)
{
    volatile uint32_t *d = STATUS->debug;
    d[0] = usb.resets, d[1] = usb.setups, d[2] = usb.stalls, d[3] = usb.last_stall;
    d[4] = uac.packets, d[5] = uac.frames, d[6] = uac.underruns, d[7] = uac.overruns;
    d[8] = usb.out_lost, d[9] = usb.in_lost, d[10] = usb.fb_sent, d[11] = uac.feedback;
    d[12] = uac.fill_min, d[13] = uac.fill_max, d[14] = (uint32_t)(int32_t)uac.volume, d[15] = uac.mute;
    d[16] = usb.isr_max, d[17] = usb.opens, d[18] = usb.connects, d[19] = usb.vbus;
}

int main(void)
{
    board_init(28);
    leds_init();
    power_init();
    handpan_init(AUDIO_RATE);
    drums_init(AUDIO_RATE);
    bass_init(AUDIO_RATE);
    ambience_init(AUDIO_RATE);
    room_init(AUDIO_RATE);
    rainstick_init(AUDIO_RATE);
    log_init(sizeof(struct rec));
    audio_init();
    uint32_t vol = 40;
    audio_volume(vol);
    audio_mute(0);
    usb_init();

    uint32_t last_b = 0, held = 0, next_s = 1000, next_led = 0, red_until = 0, lost = 0, packets = 0, frames = 0;
    uint32_t end = 0, last_lines = 0xFFFFFFFFu, above = 0;
    while (!end || !usb.configured) { /* PA9 can stay high with no cable (test 3b), PB1 is low on a USB-A port (3c) */
        uint32_t now = millis(), b = buttons() & 3u, pressed = b & ~last_b;
        usb_poll();
        while (seen_tail != seen_head) {
            uint32_t t = seen_tail % SEEN;
            struct rec r = now_rec(seen[t].ms, 1, seen[t].w0, seen[t].w1, (uint32_t)seen[t].result);
            log_add(&r);
            seen_tail++;
        }
        last_b = b;
        if (pressed & 1u && vol < 100)
            vol += 5;
        if (pressed & 2u && vol > 0)
            vol -= 5;
        held = b == 3u ? (held ? held : now) : 0;
        if (held && now - held > 2000)
            end = END_BUTTON;
        if (now > 30u * 60000u && !end)
            end = END_TIMEOUT;
        if (uac.underruns + uac.overruns != lost) {
            lost = uac.underruns + uac.overruns;
            red_until = now + 1000;
        }
        if (now >= next_led) {
            next_led = now + 50;
            audio_volume(vol);
            static const uint8_t color[4][3] = {{0, 0, 0}, {160, 80, 0}, {0, 0, 160}, {0, 160, 0}};
            int n = uac.playing ? 3 : usb.alt ? 2 : usb.configured ? 1 : 0;
            for (int p = 0; p < 7; p++)
                led_rgb(p, p < n ? color[n][0] : 0, p < n ? color[n][1] : 0, p < n ? color[n][2] : 0);
            uint32_t mv = cc_mv();
            above = mv > 250u ? 1u : mv < 150u ? 0u : above;
            uint32_t lines = pins() | above << 5;
            if (!n && usb.vbus)
                led_rgb(0, 40, 40, 40);
            if (!n && above)
                led_rgb(1, 40, 30, 0);
            if (lines != last_lines) {
                last_lines = lines;
                struct rec r = now_rec(now, 2, mv, lines, 0);
                log_add(&r);
            }
            led_rgb(7, now < red_until || (end && now / 250 % 2) ? 200 : 0, 0, 0);
            leds_flush();
            status();
        }
        if (now >= next_s) {
            next_s += 1000;
            struct rec r = now_rec(now, 0, uac.packets - packets, uac.frames - frames, uac.fill_q8);
            packets = uac.packets, frames = uac.frames;
            log_add(&r);
        }
    }
    status();
    audio_mute(1);
    leds_shutdown();
    enter_dfu(end);
}
