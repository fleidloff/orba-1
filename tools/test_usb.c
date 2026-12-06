/* PRD 0025: checks of firmware/handpan/uac.c on the Mac. The descriptors add up, the class requests answer as a host
 * expects, the music comes out at the right level, and the feedback keeps the ring buffer near its target for two
 * minutes when the host clock is off by -200, 0 or +200 ppm. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "uac.h"

static int fails;

static void check(int ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    fails += !ok;
}

static void descriptors(void)
{
    uint16_t len = 0;
    const uint8_t *d = uac_descriptor(0x0100, &len);
    check(d && len == 18 && d[0] == 18 && d[1] == 1 && d[7] == 64, "device descriptor");
    d = uac_descriptor(0x0200, &len);
    check(d && len == (d[2] | d[3] << 8), "configuration: wTotalLength is its length");
    int sum = 0, ac_sum = 0, ac_total = -1, out_packet = -1, sync = -1, rate = -1, fb_ep = -1;
    for (int i = 0; i < len && d[i]; i += d[i]) {
        sum += d[i];
        if (d[i + 1] == 0x24 && i < 9 + 9 + 40 + 9) /* class-specific, before the streaming interface */
            ac_sum += d[i];
        if (d[i + 1] == 0x24 && d[i + 2] == 1 && ac_total < 0)
            ac_total = d[i + 5] | d[i + 6] << 8;
        if (d[i + 1] == 5 && d[i + 2] == UAC_EP_OUT)
            out_packet = d[i + 4] | d[i + 5] << 8, sync = d[i + 8];
        if (d[i + 1] == 5 && d[i + 2] == UAC_EP_FB)
            fb_ep = d[i + 4];
        if (d[i + 1] == 0x24 && d[i + 2] == 2 && d[i] == 11)
            rate = d[i + 8] | d[i + 9] << 8 | d[i + 10] << 16;
    }
    check(sum == len, "configuration: the descriptors add up to wTotalLength");
    check(ac_total == ac_sum, "audio control header: wTotalLength");
    check(out_packet == UAC_PACKET && UAC_PACKET == 49 * 4, "music endpoint: 49 frames of 16-bit stereo");
    check(sync == UAC_EP_FB && fb_ep == 3, "feedback endpoint: 3 bytes, named by the music endpoint");
    check(rate == 48000, "format: 48 kHz");
    for (int i = 0; i < 3; i++) {
        d = uac_descriptor((uint16_t)(0x0300 | i), &len);
        check(d && d[1] == 3 && len == d[0] && len % 2 == 0, "string descriptor");
    }
    check(!uac_descriptor(0x0303, &len) && !uac_descriptor(0x0600, &len), "no string 3, no device qualifier");
}

static int request(uint8_t type, uint8_t req, uint8_t cs, uint8_t entity, uint8_t *data)
{
    uint8_t s[8] = {type, req, 0, cs, 0, entity, 2, 0};
    return uac_request(s, data);
}

static void requests(void)
{
    uint8_t d[4];
    uac_open(0);
    check(request(0xA1, 0x82, 2, 2, d) == 2 && (int16_t)(d[0] | d[1] << 8) == UAC_VOL_MIN, "volume: GET_MIN");
    check(request(0xA1, 0x83, 2, 2, d) == 2 && (int16_t)(d[0] | d[1] << 8) == 0, "volume: GET_MAX");
    check(request(0xA1, 0x84, 2, 2, d) == 2 && (d[0] | d[1] << 8) == UAC_VOL_RES, "volume: GET_RES");
    d[0] = (uint8_t)(-10 * 256), d[1] = (uint8_t)((-10 * 256) >> 8);
    check(request(0x21, 0x01, 2, 2, d) == 0 && uac.volume == -10 * 256, "volume: SET_CUR -10 dB");
    check(fabsf(uac.gain - 0.5f * powf(10.0f, -0.5f)) < 1e-4f, "volume: -10 dB is the gain");
    check(request(0xA1, 0x81, 2, 2, d) == 2 && (int16_t)(d[0] | d[1] << 8) == -10 * 256, "volume: GET_CUR");
    d[0] = 1;
    check(request(0x21, 0x01, 1, 2, d) == 0 && uac.gain == 0.0f, "mute: SET_CUR silences");
    check(request(0xA1, 0x81, 1, 2, d) == 1 && d[0] == 1, "mute: GET_CUR");
    d[0] = 0;
    request(0x21, 0x01, 1, 2, d);
    d[0] = 0, d[1] = 0;
    request(0x21, 0x01, 2, 2, d);
    check(request(0xA1, 0x81, 2, 3, d) < 0 && request(0xA1, 0x81, 3, 2, d) < 0, "other units and controls stall");
    check(request(0xA2, 0x81, 1, 0, d) == 3 && (d[0] | d[1] << 8 | d[2] << 16) == 48000, "sampling rate: GET_CUR");

    uac_open(1);
    uint32_t frames[UAC_TARGET];
    for (unsigned i = 0; i < UAC_TARGET; i++)
        frames[i] = (uint32_t)(uint16_t)16384 | (uint32_t)(uint16_t)-16384 << 16;
    uac_put(frames, UAC_TARGET);
    float l[64], r[64];
    check(uac_take(l, r, 64) && fabsf(l[0] - 0.25f) < 1e-6f && fabsf(r[63] + 0.25f) < 1e-6f,
          "music: left and right at -6 dB (0 dB host volume)");
    uac_open(0);
    check(!uac_take(l, r, 64), "a closed stream gives no music");
}

/* The host sends each 1 ms what the feedback asks for (read every 8 ms), the Orba takes 64 frames every 64 /
 * 47,991.07 s. */
static void feedback(double ppm)
{
    memset(&uac, 0, sizeof uac);
    uac_open(1);
    const double block_ns = 64e9 / 47991.0714, frame_ns = 1e6 * (1.0 + ppm * 1e-6);
    double t_frame = 0, t_block = 0, acc = 0, fb_sum = 0;
    uint32_t fb_used = UAC_FB_NOMINAL, fill_min = UAC_RING, fill_max = 0, sofs = 0, fb_n = 0;
    uint32_t frames[49] = {0};
    float l[64], r[64];
    while (t_frame < 120e9) {
        if (t_frame <= t_block) {
            if (sofs % 8 == 0)
                fb_used = uac.feedback ? uac.feedback : UAC_FB_NOMINAL;
            acc += fb_used / 16384.0;
            uint32_t n = (uint32_t)acc;
            n = n > 49 ? 49 : n;
            acc -= n;
            uac_put(frames, n);
            uint32_t fb = uac_feedback();
            if (t_frame > 60e9)
                fb_sum += fb, fb_n++;
            sofs++;
            t_frame += frame_ns;
        } else {
            uac_take(l, r, 64);
            t_block += block_ns;
        }
        uint32_t fill = uac.head - uac.tail;
        if (uac.playing && t_frame > 1e9) {
            fill_min = fill < fill_min ? fill : fill_min;
            fill_max = fill > fill_max ? fill : fill_max;
        }
    }
    double want = 47.9910714 * (1.0 + ppm * 1e-6) * 16384.0, got = fb_sum / fb_n; /* frames in one host ms */
    char what[160];
    snprintf(what, sizeof what,
             "host clock %+.0f ppm: no underrun or overrun, fill %u..%u of %u, feedback %.0f (needs %.0f)", ppm,
             fill_min, fill_max, UAC_RING, got, want);
    check(!uac.underruns && !uac.overruns && fill_min >= 32 && fill_max <= UAC_RING - 64 && fabs(got - want) < 2.0,
          what);
}

int main(void)
{
    descriptors();
    requests();
    feedback(-200.0);
    feedback(0.0);
    feedback(200.0);
    printf(fails ? "%d checks failed\n" : "all checks passed\n", fails);
    return fails != 0;
}
