/* PRD 0025: the USB device on the USB-C port (OTG FS on PA11 / PA12), bare metal. Control transfers on EP0, the music
 * on EP1 OUT, the feedback on EP1 IN; the audio class is uac.c. */
#pragma once
#include <stdint.h>

struct usb_state {
    uint32_t resets, setups, stalls, last_stall, opens, out_lost, in_lost, fb_sent, isr_max, connects;
    uint8_t configured, alt, vbus;
};
extern struct usb_state usb;

void usb_init(void); /* connects when USB power is there; the rest runs in the interrupt, below the audio interrupt */
/* Main loop: USB power (power_usb, PC2; power_init first), 50 ms stable: off the bus when it goes, a fresh start when
 * it comes. */
void usb_poll(void);
/* Each setup request and its answer (bytes, or -1 for a stall), in the USB interrupt. Empty unless an image has one. */
void usb_setup_seen(const uint8_t *setup, int result);
