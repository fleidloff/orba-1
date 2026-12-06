#include "uac.h"

#define MUSIC_LEVEL 0.5f /* -6 dB: room for the Orba on top */
#define FB_GAIN 8        /* 10.14 units for each frame of fill error: 64 frames off = 0.07 % */
#define FB_LIMIT 3932u   /* 0.5 % */

struct uac uac;

/* pid.codes test VID/PID 1209:0001; a real PID before the public release. */
static const uint8_t device[18] = {18, 1, 0x00, 0x02, 0, 0, 0, 64, 0x09, 0x12, 0x01, 0x00, 0x00, 0x01, 1, 2, 0, 1};

#define AC_LEN (9 + 12 + 10 + 9)
#define CONFIG_LEN (9 + 9 + AC_LEN + 9 + 9 + 7 + 11 + 9 + 7 + 9)
static const uint8_t config[CONFIG_LEN] = {
    9, 2, CONFIG_LEN, 0, 2, 1, 0, 0x80, 50, /* bus powered, 100 mA */
    9, 4, 0, 0, 0, 1, 1, 0, 0,              /* interface 0: audio control */
    9, 0x24, 1, 0x00, 0x01, AC_LEN, 0, 1, 1,
    12, 0x24, 2, 1, 0x01, 0x01, 0, 2, 0x03, 0x00, 0, 0, /* input terminal 1: USB streaming, left and right */
    10, 0x24, 6, 2, 1, 1, 0x03, 0, 0, 0,                /* feature unit 2: master mute and volume */
    9, 0x24, 3, 3, 0x01, 0x03, 0, 2, 0,                 /* output terminal 3: speaker */
    9, 4, 1, 0, 0, 1, 2, 0, 0,                          /* interface 1, alternate 0: no stream */
    9, 4, 1, 1, 2, 1, 2, 0, 0,                          /* interface 1, alternate 1: the stream */
    7, 0x24, 1, 1, 1, 0x01, 0x00,                       /* from terminal 1, PCM */
    11, 0x24, 2, 1, 2, 2, 16, 1, 0x80, 0xBB, 0x00,      /* type I, 2 channels, 16 bit, 48 kHz */
    9, 5, UAC_EP_OUT, 0x05, UAC_PACKET, 0, 1, 0, UAC_EP_FB, /* isochronous, asynchronous */
    7, 0x25, 1, 0, 0, 0, 0,
    9, 5, UAC_EP_FB, 0x01, 3, 0, 1, 3, 0, /* feedback: 3 bytes, every 8 ms */
};

static const uint8_t lang[4] = {4, 3, 0x09, 0x04};
static const uint8_t maker[14] = {14, 3, 'o', 0, 'r', 0, 'b', 0, 'a', 0, '-', 0, '1', 0};
static const uint8_t product[10] = {10, 3, 'O', 0, 'r', 0, 'b', 0, 'a', 0};

const uint8_t *uac_descriptor(uint16_t wvalue, uint16_t *len)
{
    static const uint8_t *const strings[3] = {lang, maker, product};
    const uint8_t *d = 0;
    switch (wvalue >> 8) {
    case 1:
        d = device;
        break;
    case 2:
        d = config;
        *len = CONFIG_LEN;
        return d;
    case 3:
        d = (wvalue & 0xFF) < 3 ? strings[wvalue & 0xFF] : 0;
        break;
    }
    if (d)
        *len = d[0];
    return d;
}

static void set_gain(void)
{
    float g = MUSIC_LEVEL;
    for (int db = uac.volume; db <= -UAC_VOL_RES; db += UAC_VOL_RES)
        g *= 0.8912509f; /* -1 dB */
    uac.gain = uac.mute ? 0.0f : g;
}

static int put16(uint8_t *data, int v)
{
    data[0] = (uint8_t)v;
    data[1] = (uint8_t)(v >> 8);
    return 2;
}

int uac_request(const uint8_t *s, uint8_t *data)
{
    uint8_t type = s[0], req = s[1], cs = s[3], entity = s[5];
    if (type == 0x22 && req == 0x01 && cs == 1) /* SET_CUR sampling frequency: only 48 kHz */
        return 0;
    if (type == 0xA2 && req == 0x81 && cs == 1) {
        data[0] = 0x80, data[1] = 0xBB, data[2] = 0;
        return 3;
    }
    if ((type & 0x7F) != 0x21 || entity != 2 || s[2] != 0)
        return -1;
    if (cs != 1 && cs != 2) /* mute, volume */
        return -1;
    if (type == 0x21) {
        if (req != 0x01)
            return -1;
        if (cs == 1) {
            uac.mute = data[0] & 1;
            set_gain();
            return 0;
        }
        int v = (int16_t)(data[0] | data[1] << 8);
        uac.volume = (int16_t)(v < UAC_VOL_MIN ? UAC_VOL_MIN : v > 0 ? 0 : v);
        set_gain();
        return 0;
    }
    if (cs == 1) {
        if (req != 0x81)
            return -1;
        data[0] = uac.mute;
        return 1;
    }
    switch (req) {
    case 0x81:
        return put16(data, uac.volume);
    case 0x82:
        return put16(data, UAC_VOL_MIN);
    case 0x83:
        return put16(data, 0);
    case 0x84:
        return put16(data, UAC_VOL_RES);
    }
    return -1;
}

void uac_open(int on)
{
    set_gain();
    uac.playing = 0;
    uac.open = 0;
    uac.tail = uac.head;
    uac.fill_q8 = UAC_TARGET << 8;
    uac.open = on;
}

void uac_put(const uint32_t *frames, uint32_t n)
{
    if (!uac.open)
        return;
    uac.packets++;
    uint32_t h = uac.head;
    if (h - uac.tail + n > UAC_RING) {
        uac.overruns++;
        return;
    }
    for (uint32_t i = 0; i < n; i++)
        uac.ring[h++ & (UAC_RING - 1)] = frames[i];
    uac.head = h;
    uac.frames += n;
    if (!uac.playing && h - uac.tail >= UAC_TARGET)
        uac.playing = 1;
}

uint32_t uac_feedback(void)
{
    uint32_t fill = uac.head - uac.tail;
    if (uac.playing) {
        uac.fill_q8 += ((int32_t)(fill << 8) - (int32_t)uac.fill_q8) >> 7;
        uac.fill_min = fill < uac.fill_min || !uac.fill_min ? fill : uac.fill_min;
        uac.fill_max = fill > uac.fill_max ? fill : uac.fill_max;
    }
    int32_t d = (((int32_t)(UAC_TARGET << 8) - (int32_t)uac.fill_q8) * FB_GAIN) >> 8;
    d = d > (int32_t)FB_LIMIT ? (int32_t)FB_LIMIT : d < -(int32_t)FB_LIMIT ? -(int32_t)FB_LIMIT : d;
    return uac.feedback = (uint32_t)((int32_t)UAC_FB_NOMINAL + d);
}

int uac_take(float *l, float *r, int n)
{
    if (!uac.playing)
        return 0;
    uint32_t t = uac.tail;
    if (uac.head - t < (uint32_t)n) {
        uac.underruns++;
        uac.playing = 0;
        return 0;
    }
    float g = uac.gain * (1.0f / 32768.0f);
    for (int i = 0; i < n; i++) {
        uint32_t w = uac.ring[t++ & (UAC_RING - 1)];
        l[i] = (float)(int16_t)w * g;
        r[i] = (float)(int16_t)(w >> 16) * g;
    }
    uac.tail = t;
    return 1;
}
