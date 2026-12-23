/* The sound chip of the Tandy 1000, an SN76496 of Texas Instruments: three square waves and a noise, each with a volume
 * of its own. From descriptions of the chip: en.wikipedia.org/wiki/Texas_Instruments_SN76489 and
 * smspower.org/Development/SN76489. */
#include "chips.h"

enum { CLOCK = 3579545, BEATS = 16 };   /* it counts once in 16 beats of its clock */
enum { TONE_COUNT = 3, NOISE = 3, VOICE_COUNT = 4 };
enum { COMMAND = 0x80, VOLUME = 0x10 }; /* bits of a byte for the chip */

static uint8_t command;                 /* the last one; bytes without a command belong to it as well */
static uint16_t periods[TONE_COUNT];
static uint8_t noise_kind;
static uint8_t volumes[VOICE_COUNT] = { 15, 15, 15, 15 };

static uint64_t half_wave(uint16_t period)
{
    enum { LONGEST = 0x400 };           /* a period of 0 */

    return (uint64_t)(period ? period : LONGEST) * BEATS * LEVEL_RATE;
}

static void next_tone_half(Wave *wave);
static void next_noise(Wave *wave);
static Wave waves[VOICE_COUNT] = {
    { .next = next_tone_half }, { .next = next_tone_half }, { .next = next_tone_half }, { .next = next_noise }
};

static void next_tone_half(Wave *wave)
{
    wave->high = !wave->high;
    wave->left = half_wave(periods[wave - waves]);
}

/* The noise comes from 15 bits that move on one after the other. A new one is made from two of them. */
enum { FIRST_BITS = 0x4000 };
static uint16_t noise_bits = FIRST_BITS;

static void next_noise(Wave *wave)
{
    enum { WHITE = 4, SPEED = 3, LIKE_LAST_TONE = 3 };
    const uint8_t speed = noise_kind & SPEED;
    const int new_bit = (noise_kind & WHITE ? noise_bits ^ noise_bits >> 4 : noise_bits) & 1;

    noise_bits = (uint16_t)(noise_bits >> 1 | new_bit << 14);
    wave->high = noise_bits & 1;
    wave->left = 2 * half_wave(speed == LIKE_LAST_TONE ? periods[TONE_COUNT - 1] : (uint16_t)(0x10 << speed));
}

/* 1vvtdddd is a command: voice, tone or volume, and the lowest 4 bits. 0-dddddd gives the other 6 bits of a period. */
void tandy_chip_write(uint8_t value)
{
    enum { LOW = 0xF, HIGH = 0x3F };
    int voice;

    if (value & COMMAND)
        command = value;
    voice = command >> 5 & 3;
    if (command & VOLUME)
        volumes[voice] = value & LOW;
    else if (voice == NOISE) {
        noise_kind = value;
        noise_bits = FIRST_BITS;
    } else if (value & COMMAND)
        periods[voice] = (uint16_t)((periods[voice] & ~LOW) | (value & LOW));
    else
        periods[voice] = (uint16_t)((periods[voice] & LOW) | (value & HIGH) << 4);
}

/* Every step of the volume is 2 decibels, and the last one is silence. */
float tandy_chip_level(void)
{
    static const float loudness[16] = { 1, .7943f, .6310f, .5012f, .3981f, .3162f, .2512f, .1995f,
                                        .1585f, .1259f, .1f, .0794f, .0631f, .0501f, .0398f, 0 };
    float level = 0;

    for (int n = 0; n < VOICE_COUNT; n++)
        if (loudness[volumes[n]] > 0)
            level += loudness[volumes[n]] * wave_level(&waves[n], CLOCK);
    return level;
}
