/* The loudspeaker of the PC. The third counter of the timer chip, an 8253, makes a square wave for it: the counter
 * begins with a number and goes down 1,193,182 times a second. The wave is high for the first half of the number and
 * low for the second one. */
#include "chips.h"

enum { CLOCK = TIMER_CLOCK };
enum { COUNTER_RUNS = 1, SPEAKER_CONNECTED = 2 };       /* the switches */

static uint8_t switches;
static uint16_t count;                  /* 0 = 0x10000 */
static uint8_t low_byte;
static bool low_byte_is_there;

static void begin_half(Wave *wave, bool high)
{
    const uint32_t whole = count ? count : 0x10000;

    wave->high = high;
    wave->left = (uint64_t)((whole + high) / 2) * LEVEL_RATE;   /* the first half of an odd number is the longer one */
}

/* Only here does the chip look at a new number, so no wave is ever cut off in the middle. */
static void next_half(Wave *wave)
{
    begin_half(wave, !wave->high);
}

static Wave wave = { .next = next_half };

uint8_t speaker_switches(void)
{
    return switches;
}

void speaker_switches_write(uint8_t value)
{
    if (value & ~switches & COUNTER_RUNS)
        begin_half(&wave, true);
    switches = value;
}

/* The driver has only one command for the chip: a square wave, and both bytes of the number will come. */
void speaker_control_write(void)
{
    low_byte_is_there = false;
}

void speaker_count_write(uint8_t value)
{
    if (low_byte_is_there)
        count = (uint16_t)(low_byte | value << 8);
    else
        low_byte = value;
    low_byte_is_there = !low_byte_is_there;
}

float speaker_level(void)
{
    const float level = switches & COUNTER_RUNS ? wave_level(&wave, CLOCK) : 1;

    return switches & SPEAKER_CONNECTED ? level : 0;
}
