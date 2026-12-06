#include "usb.h"
#include "board.h"
#include "power.h"
#include "uac.h"

/* RM0431, USB on-the-go full-speed: device mode, slave (no DMA), the embedded PHY. */
#define OTG 0x50000000u
#define GOTGCTL REG(OTG + 0x000)
#define GAHBCFG REG(OTG + 0x008)
#define GUSBCFG REG(OTG + 0x00C)
#define GRSTCTL REG(OTG + 0x010)
#define GINTSTS REG(OTG + 0x014)
#define GINTMSK REG(OTG + 0x018)
#define GRXSTSP REG(OTG + 0x020)
#define GRXFSIZ REG(OTG + 0x024)
#define DIEPTXF0 REG(OTG + 0x028)
#define GCCFG REG(OTG + 0x038)
#define DIEPTXF1 REG(OTG + 0x104)
#define DCFG REG(OTG + 0x800)
#define DCTL REG(OTG + 0x804)
#define DSTS REG(OTG + 0x808)
#define DIEPMSK REG(OTG + 0x810)
#define DOEPMSK REG(OTG + 0x814)
#define DAINT REG(OTG + 0x818)
#define DAINTMSK REG(OTG + 0x81C)
#define DIEPCTL(n) REG(OTG + 0x900 + 0x20 * (n))
#define DIEPINT(n) REG(OTG + 0x908 + 0x20 * (n))
#define DIEPTSIZ(n) REG(OTG + 0x910 + 0x20 * (n))
#define DOEPCTL(n) REG(OTG + 0xB00 + 0x20 * (n))
#define DOEPINT(n) REG(OTG + 0xB08 + 0x20 * (n))
#define DOEPTSIZ(n) REG(OTG + 0xB10 + 0x20 * (n))
#define PCGCCTL REG(OTG + 0xE00)
#define FIFO(n) REG(OTG + 0x1000 * ((n) + 1)) /* a read from any of them pops the receive FIFO */
#define RCC_AHB2ENR REG(RCC + 0x34)
#define NVIC_IPR(n) (*(volatile uint8_t *)(0xE000E400u + (n)))
#define IRQ_OTG_FS 67

#define EPENA (1u << 31)
#define EPDIS (1u << 30)
#define SODDFRM (1u << 29)
#define SEVNFRM (1u << 28)
#define SNAK (1u << 27)
#define CNAK (1u << 26)
#define STALL (1u << 21)
#define ISO (1u << 18)
#define USBAEP (1u << 15)
#define ODD (1u << 16)
#define XFRC 1u
#define EPDISD 2u
#define STUP 8u
#define SOF (1u << 3)
#define RXFLVL (1u << 4)
#define USBRST (1u << 12)
#define ENUMDNE (1u << 13)
#define IEPINT (1u << 18)
#define OEPINT (1u << 19)
#define IISOIXFR (1u << 20)
#define INCOMPISOOUT (1u << 21)

struct usb_state usb;
static uint32_t vbus_since;

__attribute__((weak)) void usb_setup_seen(const uint8_t *setup, int result)
{
    (void)setup;
    (void)result;
}
static uint32_t setup_words[2];
#define setup ((uint8_t *)setup_words)
static uint32_t ctrl[16]; /* the data stage of a control OUT request */
static uint32_t ctrl_got, pending_out, fb_busy;
static uint32_t packet[UAC_PACKET / 4];

static void grst_wait(uint32_t bit)
{
    for (uint32_t n = 0; n < 200000 && GRSTCTL & bit; n++) {
    }
}

static void flush_tx(uint32_t fifo)
{
    GRSTCTL = 1u << 5 | fifo << 6;
    grst_wait(1u << 5);
}

static uint32_t frame(void)
{
    return DSTS >> 8 & 1u;
}

static void ep0_in(const uint8_t *p, uint32_t len)
{
    DIEPTSIZ(0) = (len ? (len + 63) / 64 : 1) << 19 | len;
    DIEPCTL(0) |= EPENA | CNAK;
    for (uint32_t i = 0; i < len; i += 4) {
        uint32_t w = 0;
        for (uint32_t k = 0; k < 4 && i + k < len; k++)
            w |= (uint32_t)p[i + k] << 8 * k;
        FIFO(0) = w;
    }
}

static void ep0_out(void)
{
    DOEPTSIZ(0) = 3u << 29 | 1u << 19 | 64u;
    DOEPCTL(0) |= EPENA | CNAK;
}

/* The packet of frame n + 1 comes after the one of frame n: wait for the other parity. */
static void music_arm(void)
{
    DOEPTSIZ(1) = 1u << 19 | UAC_PACKET;
    DOEPCTL(1) |= EPENA | CNAK | (frame() ? SEVNFRM : SODDFRM);
}

static void set_alt(uint32_t alt)
{
    usb.alt = (uint8_t)alt;
    uac_open((int)alt);
    if (alt) {
        usb.opens++;
        if (!(DOEPCTL(1) & EPENA))
            music_arm();
    }
}

static void configure(uint32_t c)
{
    usb.configured = (uint8_t)c;
    set_alt(0);
    if (!c)
        return;
    DOEPCTL(1) = USBAEP | ISO | SNAK | UAC_PACKET;
    DIEPCTL(1) = USBAEP | ISO | SNAK | 1u << 22 | 3u; /* TX FIFO 1, 3 bytes */
    DAINTMSK |= 1u << 1 | 1u << 17;
}

static int standard(const uint8_t *s, const uint8_t **p)
{
    static uint8_t reply[2];
    uint32_t value = s[2] | s[3] << 8, index = s[4] | s[5] << 8;
    *p = reply;
    reply[0] = reply[1] = 0;
    switch (s[1]) {
    case 0: /* GET_STATUS */
        return s[0] & 0x80 ? 2 : -1;
    case 1: /* CLEAR_FEATURE */
    case 3: /* SET_FEATURE */
        return 0;
    case 5: /* SET_ADDRESS: set before the status stage, as ST's HAL does */
        DCFG = (DCFG & ~(0x7Fu << 4)) | (value & 0x7Fu) << 4;
        return 0;
    case 6: { /* GET_DESCRIPTOR */
        uint16_t len;
        *p = uac_descriptor((uint16_t)value, &len);
        return *p && s[0] == 0x80 ? len : -1;
    }
    case 8: /* GET_CONFIGURATION */
        reply[0] = usb.configured;
        return 1;
    case 9: /* SET_CONFIGURATION */
        if (value > 1)
            return -1;
        configure(value);
        return 0;
    case 10: /* GET_INTERFACE */
        reply[0] = index == 1 ? usb.alt : 0;
        return 1;
    case 11: /* SET_INTERFACE */
        if (!usb.configured || index > 1 || value > index)
            return -1;
        if (index == 1)
            set_alt(value);
        return 0;
    }
    return -1;
}

static void on_setup(void)
{
    usb.setups++;
    uint32_t len = setup[6] | setup[7] << 8;
    const uint8_t *p = (const uint8_t *)ctrl;
    int n;
    if ((setup[0] & 0x60) == 0x20) {
        if (!(setup[0] & 0x80) && len) {
            pending_out = 1;
            ctrl_got = 0;
            ep0_out();
            usb_setup_seen(setup, 0);
            return;
        }
        n = uac_request(setup, (uint8_t *)ctrl);
    } else {
        n = (setup[0] & 0x60) ? -1 : standard(setup, &p);
    }
    usb_setup_seen(setup, n);
    if (n < 0) {
        usb.stalls++;
        usb.last_stall = setup[0] | setup[1] << 8 | (uint32_t)(setup[2] | setup[3] << 8) << 16;
        DIEPCTL(0) |= STALL;
        DOEPCTL(0) |= STALL;
    } else {
        ep0_in(p, (uint32_t)n < len ? (uint32_t)n : len);
    }
    ep0_out();
}

static void on_ep0_out(void)
{
    if (pending_out) {
        pending_out = 0;
        int n = uac_request(setup, (uint8_t *)ctrl);
        usb_setup_seen(setup, n < 0 ? -1 : (int)ctrl_got);
        if (n < 0) {
            usb.stalls++;
            DIEPCTL(0) |= STALL;
        } else {
            ep0_in(0, 0);
        }
    }
    ep0_out();
}

static void receive(void)
{
    uint32_t s = GRXSTSP, ep = s & 0xFu, n = s >> 4 & 0x7FFu, kind = s >> 17 & 0xFu, words = (n + 3) / 4;
    if (kind != 2 && kind != 6)
        return;
    for (uint32_t i = 0; i < words; i++) {
        uint32_t w = FIFO(0);
        if (ep == 1 && i < UAC_PACKET / 4)
            packet[i] = w;
        else if (ep == 0 && kind == 6 && i < 2)
            setup_words[i] = w;
        else if (ep == 0 && kind == 2 && ctrl_got / 4 + i < sizeof ctrl / 4)
            ctrl[ctrl_got / 4 + i] = w;
    }
    if (ep == 1)
        uac_put(packet, n / 4 < UAC_PACKET / 4 ? n / 4 : UAC_PACKET / 4);
    else if (kind == 2)
        ctrl_got += n;
}

static void reset(void)
{
    usb.resets++;
    DCTL &= ~1u;
    flush_tx(0x10);
    for (int n = 0; n < 2; n++) {
        DIEPINT(n) = 0xFB7Fu;
        DOEPINT(n) = 0xFB7Fu;
        DIEPCTL(n) &= ~STALL;
        DOEPCTL(n) = (DOEPCTL(n) & ~STALL) | SNAK;
    }
    DAINTMSK = 1u | 1u << 16;
    DOEPMSK = XFRC | STUP;
    DIEPMSK = XFRC;
    DCFG &= ~(0x7Fu << 4);
    DOEPTSIZ(0) = 3u << 29 | 1u << 19 | 64u;
    usb.configured = 0;
    pending_out = fb_busy = 0;
    set_alt(0);
}

void otg_fs_irq(void)
{
    uint32_t t0 = DWT_CYCCNT, st = GINTSTS & GINTMSK;
    if (st & USBRST) {
        GINTSTS = USBRST;
        reset();
    }
    if (st & ENUMDNE) {
        GINTSTS = ENUMDNE;
        DIEPCTL(0) &= ~3u; /* 64 bytes */
        DCTL |= 1u << 8;   /* CGINAK */
    }
    while (GINTSTS & RXFLVL)
        receive();
    if (st & OEPINT) {
        uint32_t d = DAINT;
        if (d & 1u << 16) {
            uint32_t i = DOEPINT(0);
            DOEPINT(0) = i;
            if (i & XFRC)
                on_ep0_out();
            if (i & STUP)
                on_setup();
        }
        if (d & 1u << 17) {
            uint32_t i = DOEPINT(1);
            DOEPINT(1) = i;
            if (i & XFRC)
                music_arm();
        }
    }
    if (st & IEPINT) {
        uint32_t d = DAINT;
        if (d & 1u)
            DIEPINT(0) = DIEPINT(0);
        if (d & 2u) {
            uint32_t i = DIEPINT(1);
            DIEPINT(1) = i;
            if (i & XFRC) {
                fb_busy = 0;
                usb.fb_sent++;
            }
        }
    }
    if (st & INCOMPISOOUT) { /* the music packet of this frame did not come: wait for the next frame's parity */
        GINTSTS = INCOMPISOOUT;
        if (DOEPCTL(1) & EPENA) {
            DOEPCTL(1) |= frame() ? SEVNFRM : SODDFRM;
            usb.out_lost += usb.alt;
        }
    }
    if (st & IISOIXFR) { /* the host did not ask for the feedback in this frame: take it back, send it again */
        GINTSTS = IISOIXFR;
        if (DIEPCTL(1) & EPENA) {
            DIEPCTL(1) |= SNAK | EPDIS;
            for (uint32_t n = 0; n < 10000 && !(DIEPINT(1) & EPDISD); n++) {
            }
            DIEPINT(1) = EPDISD;
            flush_tx(1);
            usb.in_lost++;
        }
        fb_busy = 0;
    }
    if (st & SOF) {
        GINTSTS = SOF;
        uint32_t fb = uac_feedback();
        if (usb.alt && !fb_busy) {
            DIEPTSIZ(1) = 1u << 29 | 1u << 19 | 3u;
            DIEPCTL(1) |= EPENA | CNAK | (frame() ? SODDFRM : SEVNFRM);
            FIFO(1) = fb;
            fb_busy = 1;
        }
    }
    uint32_t dt = DWT_CYCCNT - t0;
    if (dt > usb.isr_max)
        usb.isr_max = dt;
}

static void stop(void)
{
    NVIC_ICER(IRQ_OTG_FS / 32) = 1u << (IRQ_OTG_FS % 32);
    DCTL |= 2u;
    usb.configured = 0;
    usb.alt = 0;
    uac_open(0);
    pending_out = fb_busy = 0;
}

/* A fresh core each time USB power comes: no state of the last host is left. */
static void start(void)
{
    usb.connects++;
    RCC_AHB2RSTR |= 1u << 7;
    RCC_AHB2RSTR &= ~(1u << 7);
    GUSBCFG |= 1u << 6; /* the full-speed PHY */
    for (uint32_t n = 0; n < 200000 && !(GRSTCTL & 1u << 31); n++) {
    }
    GRSTCTL |= 1u; /* core soft reset */
    grst_wait(1u);
    GCCFG = 1u << 16;                                                         /* PHY on, no VBUS sensing */
    GUSBCFG = (GUSBCFG & ~(1u << 29 | 0xFu << 10)) | 1u << 30 | 6u << 10;   /* device mode, turnaround 6 */
    delay_ms(50);
    GOTGCTL |= 1u << 6 | 1u << 7; /* B-session valid by override: usb_poll reads PA9 */
    PCGCCTL = 0;
    DCTL |= 2u; /* stay off the bus until all is set */
    DCFG = 3u;  /* full speed, address 0 */

    flush_tx(0x10);
    GRSTCTL = 1u << 4;
    grst_wait(1u << 4);
    DIEPMSK = DOEPMSK = DAINTMSK = 0;
    for (int n = 0; n < 6; n++) {
        DIEPCTL(n) = DIEPCTL(n) & EPENA ? EPDIS | SNAK : 0;
        DOEPCTL(n) = DOEPCTL(n) & EPENA ? EPDIS | SNAK : 0;
        DIEPTSIZ(n) = DOEPTSIZ(n) = 0;
        DIEPINT(n) = DOEPINT(n) = 0xFB7Fu;
    }
    GRXFSIZ = 128;                 /* words; 320 in all */
    DIEPTXF0 = 32u << 16 | 128u;   /* EP0: 128 bytes, the configuration descriptor in one go */
    DIEPTXF1 = 16u << 16 | 160u;   /* the feedback */
    GINTSTS = 0xBFFFFFFFu;
    GINTMSK = SOF | RXFLVL | USBRST | ENUMDNE | IEPINT | OEPINT | IISOIXFR | INCOMPISOOUT;
    NVIC_IPR(IRQ_OTG_FS) = 0x80; /* below the audio interrupt (0) */
    NVIC_ISER(IRQ_OTG_FS / 32) = 1u << (IRQ_OTG_FS % 32);
    GAHBCFG = 1u;
    DCTL &= ~2u;
}

void usb_init(void)
{
    RCC_AHB2ENR |= 1u << 7;
    (void)RCC_AHB2ENR;
    pin_af(GPIOA, 11, 10, 0, PULL_NONE, 3);
    pin_af(GPIOA, 12, 10, 0, PULL_NONE, 3);
    /* PA9 is no USB power sense once we are on the bus: with no cable, the D+ pull-up feeds the line through the
     * port's protection diode and holds PA9 high, and a USB-C port gives no power to a line that is not near 0 V
     * (PRD 0025 tests 3c, 3d). So we follow the charger's PC2 (power_usb), and PA9's pull-down drains the line. */
    pin_in(GPIOA, 9, PULL_DOWN);
    usb.vbus = (uint8_t)power_usb();
    vbus_since = millis();
    if (usb.vbus)
        start();
}

void usb_poll(void)
{
    uint32_t now = millis();
    if ((uint32_t)power_usb() == usb.vbus) {
        vbus_since = now;
        return;
    }
    if (now - vbus_since < 50)
        return;
    usb.vbus ^= 1u;
    if (usb.vbus)
        start();
    else
        stop();
}
