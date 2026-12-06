#include "audio.h"
#include "board.h"
#include "modal.h"

#define SAI2B 0x40015C24u
#define SAI_CR1 REG(SAI2B + 0x00)
#define SAI_CR2 REG(SAI2B + 0x04)
#define SAI_FRCR REG(SAI2B + 0x08)
#define SAI_SLOTR REG(SAI2B + 0x0C)
#define SAI_DR (SAI2B + 0x1C)

#define DMA2 0x40026400u
#define DMA_HISR REG(DMA2 + 0x04)
#define DMA_HIFCR REG(DMA2 + 0x0C)
#define S6CR REG(DMA2 + 0xA0)
#define S6NDTR REG(DMA2 + 0xA4)
#define S6PAR REG(DMA2 + 0xA8)
#define S6M0AR REG(DMA2 + 0xAC)
#define S6FCR REG(DMA2 + 0xB4)

/* DMA buffer in SRAM1: .data and .bss are in DTCM. */
__attribute__((section(".sram"))) static int16_t buf[2][AUDIO_BLOCK][2];
static float mono[AUDIO_BLOCK];
static float limit_gain = 1.0f;
volatile uint32_t audio_fill_cycles;
volatile uint32_t audio_worst[AUDIO_PARTS], audio_part_max[AUDIO_PARTS];

/* Stock volume tables (0x0800DA2C headphones, 0x0800DA56 speaker): TIM3 CCR3 of 2047. */
static const uint16_t vol_hp[21] = {0, 32, 101, 128, 155, 183, 210, 239, 299, 328, 355,
                                    409, 436, 523, 580, 638, 696, 754, 813, 902, 992};
static const uint16_t vol_spk[16] = {0, 183, 210, 239, 268, 327, 354, 436, 580, 724, 902, 1051, 1234, 1390, 1547, 1611};

static int16_t pcm(float x)
{
    return (int16_t)(__builtin_fmaxf(-1.0f, __builtin_fminf(1.0f, x)) * 32767.0f);
}

static void fill(int half)
{
    uint32_t t0 = DWT_CYCCNT;
    audio_fill_cycles = t0;
    for (int i = 0; i < AUDIO_BLOCK; i++)
        mono[i] = 0;
    uint32_t t[AUDIO_PARTS + 1];
    t[0] = DWT_CYCCNT;
    const float *music_l, *music_r;
    int music = audio_mix(mono, t, &music_l, &music_r); /* PRD 0025: in stereo for headphones, (L + R) / 2 else */
    int stereo = music && audio_headphones();
    for (int i = 0; i < AUDIO_BLOCK; i++) {
        /* Peak limiter: the gain drops at once to keep 0.95, then recovers in about 40 ms. 9 handpan notes struck in
         * one block peak at 8 times one note (PRD 0003, M1). */
        float x = mono[i], a = x < 0 ? -x : x;
        if (a * limit_gain > 0.95f)
            limit_gain = 0.95f / a;
        x *= limit_gain;
        limit_gain += (1.0f - limit_gain) * 0.0005f;
        if (music) {
            float l = music_l[i], r = music_r[i], m = 0.5f * (l + r);
            buf[half][i][0] = pcm(x + (stereo ? l : m));
            buf[half][i][1] = pcm(x + (stereo ? r : m));
            continue;
        }
        int16_t s = (int16_t)(x * 32767.0f);
        buf[half][i][0] = s;
        buf[half][i][1] = s;
    }
    t[AUDIO_PARTS] = DWT_CYCCNT;
    STATUS->audio_blocks++;
    uint32_t dt = DWT_CYCCNT - t0;
    for (int p = 0; p < AUDIO_PARTS; p++)
        if (t[p + 1] - t[p] > audio_part_max[p])
            audio_part_max[p] = t[p + 1] - t[p];
    if (dt > STATUS->isr_max_cycles) {
        STATUS->isr_max_cycles = dt;
        for (int p = 0; p < AUDIO_PARTS; p++)
            audio_worst[p] = t[p + 1] - t[p];
    }
}

void dma2_stream6_irq(void)
{
    uint32_t isr = DMA_HISR;
    DMA_HIFCR = isr & (0x3Du << 16);
    if (isr & 1u << 19)
        STATUS->audio_err++;
    if (isr & 1u << 20)
        fill(0);
    if (isr & 1u << 21)
        fill(1);
}

int audio_headphones(void)
{
    int hp = (GPIO_IDR(GPIOB) >> 4) & 1;
    STATUS->hp_seen |= 1u << hp;
    return hp;
}

NOT_PER_SAMPLE void audio_volume(uint32_t v)
{
    if (v > 100)
        v = 100;
    TIM3_CCR3 = audio_headphones() ? vol_hp[v / 5] : vol_spk[(v * 154) >> 10];
}

void audio_mute(int on)
{
    GPIO_BSRR(GPIOB) = on ? 1u << 6 : 1u << (6 + 16);
}

NOT_PER_SAMPLE void audio_init(void)
{
    /* Stock 0x2001510C: PB4 sense, PB6 mute on, PB7 amplifier on, TIM3 CH3 PWM on PC8 (board_init runs TIM3). */
    pin_in(GPIOB, 4, PULL_NONE);
    pin_out(GPIOB, 6, 1, PULL_NONE);
    pin_out(GPIOB, 7, 1, PULL_NONE);
    TIM3_CCR3 = 0;
    pin_af(GPIOC, 8, 2, 0, PULL_NONE, 0);

    /* Stock SAI MspInit 0x20013918: FS PC0 AF8, SD PA0 AF10, MCLK PA1 AF10, SCK PA2 AF8, low speed. */
    RCC_APB2ENR |= 1u << 23;
    RCC_AHB1ENR |= 1u << 22;
    (void)RCC_AHB1ENR;
    pin_af(GPIOC, 0, 8, 0, PULL_NONE, 0);
    pin_af(GPIOA, 0, 10, 0, PULL_NONE, 0);
    pin_af(GPIOA, 1, 10, 0, PULL_NONE, 0);
    pin_af(GPIOA, 2, 8, 0, PULL_NONE, 0);

    /* HW 1 as stock MX_SAI2_Init + HAL_SAI_InitProtocol(MSB-justified, 16 bit extended, 2 slots), first bit offset 1:
     * master TX, 16-bit data in 32-bit slots, 64-bit frame, FS = channel, active high, MCLK = 256 fs. */
    SAI_CR1 = 0;
    SAI_CR1 = 4u << 5 | 1u << 13; /* DS 16 bit, OUTDRIV */
    SAI_CR2 = 0;
    SAI_FRCR = 63u | 31u << 8 | 1u << 16 | 1u << 17;
    SAI_SLOTR = 1u | 2u << 6 | 1u << 8 | 3u << 16;

    for (int h = 0; h < 2; h++)
        for (int i = 0; i < AUDIO_BLOCK; i++)
            buf[h][i][0] = buf[h][i][1] = 0;
    S6CR = 0;
    while (S6CR & 1u) {
    }
    DMA_HIFCR = 0x3Du << 16;
    S6PAR = SAI_DR;
    S6M0AR = (uint32_t)buf;
    S6NDTR = 2 * AUDIO_BLOCK * 2;
    S6FCR = 0; /* direct mode, as stock */
    S6CR = 3u << 25 | 3u << 16 | 1u << 13 | 1u << 11 | 1u << 10 | 1u << 8 | 1u << 6 | 1u << 4 | 1u << 3;
    NVIC_ISER(69 / 32) = 1u << (69 % 32);
    S6CR |= 1u;
    SAI_CR1 |= 1u << 17; /* DMAEN */
    SAI_CR1 |= 1u << 16; /* SAIEN */
}
