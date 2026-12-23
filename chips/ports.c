/* The ports, and the way from the chips to the samples. */
#include "chips.h"

#include <math.h>

enum {
    SPEAKER_COUNT = 0x42, SPEAKER_CONTROL = 0x43, SPEAKER_SWITCHES = 0x61, TANDY_CHIP = 0xC0, ADLIB_REGISTER = 0x388,
    ADLIB_VALUE = 0x389, MPU401_BYTES = 0x330, MPU401_COMMANDS = 0x331
};

uint8_t port_read(uint16_t port)
{
    if (port == SPEAKER_SWITCHES)
        return speaker_switches();
    if (port == MPU401_COMMANDS)
        return mpu401_state();
    if (port == MPU401_BYTES)
        return mpu401_read();
    return 0xFF;
}

void port_write(uint16_t port, uint8_t value)
{
    if (port == SPEAKER_COUNT)
        speaker_count_write(value);
    else if (port == SPEAKER_CONTROL)
        speaker_control_write();
    else if (port == SPEAKER_SWITCHES)
        speaker_switches_write(value);
    else if (port == TANDY_CHIP)
        tandy_chip_write(value);
    else if (port == ADLIB_REGISTER)
        adlib_chip_choose(value);
    else if (port == ADLIB_VALUE)
        adlib_chip_write(value);
    else if (port == MPU401_COMMANDS)
        mpu401_command(value);
    else if (port == MPU401_BYTES)
        mpu401_write(value);
}

float wave_level(Wave *wave, uint32_t clock)
{
    uint64_t rest = clock, high = 0;

    while (wave->left <= rest) {
        rest -= wave->left;
        if (wave->high)
            high += wave->left;
        wave->next(wave);
    }
    wave->left -= rest;
    if (wave->high)
        high += rest;
    return (float)high / (float)clock;
}

/* Every sample of the chip stays until the next one. The time is counted as in Wave. */
static float adlib_level(void)
{
    static uint32_t left;
    static float sample;
    uint32_t rest = ADLIB_CLOCK;
    float sum = 0;

    while (left <= rest) {
        rest -= left;
        sum += sample * (float)left;
        left = ADLIB_BEATS * LEVEL_RATE;
        sample = adlib_chip_sample();
    }
    left -= rest;
    return (sum + sample * (float)rest) / ADLIB_CLOCK;
}

/* The filter that leaves out what is too high for the samples: it would come back as wrong tones. A sinc with the window
 * of Blackman; the sum of all numbers is 1. */
enum { FILTER_SIZE = 128 };
static float filter[FILTER_SIZE];

static void filter_make(void)
{
    static const double PI = 3.14159265358979, HIGHEST = 24000 - 3500;
    double sum = 0;

    for (int i = 0; i < FILTER_SIZE; i++) {
        const double x = PI * (2 * i - (FILTER_SIZE - 1)) * HIGHEST / LEVEL_RATE, part = 2 * PI * (i + .5) / FILTER_SIZE;

        sum += filter[i] = (float)(sin(x) / x * (.42 - .5 * cos(part) + .08 * cos(2 * part)));
    }
    for (int i = 0; i < FILTER_SIZE; i++)
        filter[i] /= (float)sum;
}

static float next_sample(void)
{
    static const float SPEAKER_SHARE = .2f, TANDY_SHARE = .5f, ADLIB_SHARE = .38f;   /* about the same loudness for all */
    static float levels[2 * FILTER_SIZE];       /* all of them twice, so that the last ones are always in one piece */
    static int at;
    float sample = 0;

    for (int i = 0; i < LEVEL_RATE / SOUND_RATE; i++) {
        levels[at] = levels[at + FILTER_SIZE] = speaker_level() * SPEAKER_SHARE + tandy_chip_level() * TANDY_SHARE
                                           + adlib_level() * ADLIB_SHARE;
        at = (at + 1) % FILTER_SIZE;
    }
    for (int i = 0; i < FILTER_SIZE; i++)
        sample += levels[at + i] * filter[i];
    return sample;
}

/* The chips are between 0 and high. A loudspeaker moves around its middle; a capacitor took care of that. */
static float around_middle(float sample)
{
    static const float KEPT = .9974f, NOTHING = 1e-6f;  /* tones below 20 Hz disappear */
    static float before, result;

    result = sample - before + KEPT * result;
    before = sample;
    if (fabsf(result) < NOTHING)
        result = 0;
    return result;
}

void sound_make(float *samples, int count, void (*tick)(void))
{
    static int32_t until_tick;

    if (filter[0] == 0)
        filter_make();
    for (; count > 0; count--) {
        until_tick -= TIMER_CLOCK;
        if (until_tick < 0) {
            until_tick += TIMER_TICK * SOUND_RATE;
            tick();
        }
        *samples++ = around_middle(next_sample());
    }
}
