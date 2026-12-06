/* PRD 0025: music in over USB, audio class 1 as stock 0.15.13 (48 kHz, 16 bit, stereo, asynchronous with a feedback
 * endpoint). The descriptors, the class requests, the ring buffer and the feedback. Portable C, checked by
 * tools/test_usb.c; usb.c moves the bytes. */
#pragma once
#include <stdint.h>

#define UAC_EP_OUT 0x01u
#define UAC_EP_FB 0x81u
#define UAC_PACKET 196u /* 49 frames of 16-bit stereo, the most the host sends in 1 ms */
#define UAC_RING 512u   /* frames, a power of 2 */
#define UAC_TARGET 192u /* frames in the ring while playing: 4 ms */
/* Our true rate (board.c): 25 MHz / 25 x 430 / 5 / 7 / 256 = 47,991.07 Hz = 47.991 frames a ms, in 10.14. */
#define UAC_FB_NOMINAL 786286u
#define UAC_VOL_MIN (-60 * 256) /* 1/256 dB */
#define UAC_VOL_RES 256

struct uac {
    uint32_t ring[UAC_RING]; /* one word = one frame: left in the low half */
    volatile uint32_t head, tail;
    volatile int open, playing;
    float gain;
    int16_t volume;
    uint8_t mute;
    uint32_t fill_q8; /* the fill, smoothed, in 1/256 frames */
    uint32_t packets, frames, underruns, overruns, fill_min, fill_max, feedback;
};
extern struct uac uac;

/* GET_DESCRIPTOR: wValue = type << 8 | index. NULL: not there (stall). */
const uint8_t *uac_descriptor(uint16_t wvalue, uint16_t *len);
/* A class request (setup packet of 8 bytes). IN: fills data, returns its length. OUT: data holds the data stage,
 * returns 0. -1: stall. */
int uac_request(const uint8_t *setup, uint8_t *data);
void uac_open(int on); /* SET_INTERFACE 1: alternate 1 opens the stream, 0 closes it */
void uac_put(const uint32_t *frames, uint32_t n); /* one packet, from the USB interrupt */
uint32_t uac_feedback(void);                      /* each 1 ms (SOF): frames a ms in 10.14 */
int uac_take(float *l, float *r, int n);          /* the audio interrupt: 1 when it filled l and r with music */
