/* The chip of the AdLib card, a YM3812 of Yamaha. It has 18 operators, each of which makes a wave with a volume that rises
 * and falls. Two of them are a voice: the first one bends the wave of the second one, or both are heard side by side.
 * From descriptions of the chip: Yamaha's application manual (archive.org/details/YamahaYM3812ApplicationManual, tables
 * and pages below are from there), "OPLx decapsulated" by Matthew Gambrell and Olli Niemitalo, who have read its two
 * tables under a microscope, and en.wikipedia.org/wiki/Yamaha_OPL. The steps of tremolo and vibrato, and that a key starts
 * the wave anew, are in none of them; recordings from DOSBox confirm these. The timers, the drums and the deep tremolo and
 * vibrato are not here, because the driver does not use them. */
#include "chips.h"

#include <math.h>

enum { VOICE_COUNT = 9 };
enum { LOUDEST = 0x1FF };               /* of an envelope. A step is 3/16 decibels, and 0 is silent */
enum { TREMOLO = 0x80, VIBRATO = 0x40, STAYS = 0x20, FASTER_IF_HIGH = 0x10, MULTIPLE = 0xF };  /* bits of the settings */

typedef enum { RELEASE, ATTACK, DECAY, SUSTAIN } Stage;

typedef struct {
    uint8_t settings, level, attack_decay, sustain_release, form;   /* as in the registers */
    uint32_t phase;                     /* the lowest 21 bits are the place in the wave */
    int envelope;
    Stage stage;
} Operator;

typedef struct {
    Operator operators[2];
    uint16_t pitch;                     /* 10 bits, 3 for the octave, and whether the key is down */
    uint8_t connection;                 /* 1 = side by side; and 3 bits for the feedback */
    int last[2];                        /* what the first operator made in the last two samples */
} Voice;

static Voice voices[VOICE_COUNT];
static uint8_t chosen;                  /* register */
static uint64_t now;                    /* in samples */

/* Table 3-2: high notes are faster. 0 is "never" for them too, and the last four rates are all the same. */
static int whole_rate(const Operator *operator, const Voice *voice, int rate)
{
    enum { HIGHEST = 60 };
    const int key = voice->pitch >> 9 & 0xF;    /* the octave and its upper or lower half */

    if (rate == 0)
        return 0;
    rate = rate * 4 + (operator->settings & FASTER_IF_HIGH ? key : key >> 2);
    return rate < HIGHEST ? rate : HIGHEST;
}

/* Table 3-6: how many steps an envelope makes now. A rate has 4 bits for a power of two, and 2 for the quarters up to the
 * next one. At a rate of 4, a step takes 4096 samples. */
static int steps(int rate)
{
    const uint64_t speed = rate ? (uint64_t)(4 + rate % 4) << rate / 4 : 0;

    return (int)(((now + 1) * speed >> 15) - (now * speed >> 15));
}

/* Page 21. In every step, an attack adds an eighth of what is missing; everything else is a straight line. */
static void move_envelope(Operator *operator, const Voice *voice)
{
    enum { LOWEST = 15, REALLY_LOWEST = 31, SUSTAIN_STEP = 16 };
    const int sustain = operator->sustain_release >> 4;
    int rate = operator->sustain_release & 0xF, end = 0;

    if (operator->stage == ATTACK) {
        rate = whole_rate(operator, voice, operator->attack_decay >> 4);
        operator->envelope += ((LOUDEST + 1 - operator->envelope) * steps(rate) + 7) / 8;
        if (operator->envelope >= LOUDEST) {
            operator->envelope = LOUDEST;
            operator->stage = DECAY;
        }
        return;
    }
    if (operator->stage == DECAY) {
        rate = operator->attack_decay & 0xF;
        end = LOUDEST - (sustain == LOWEST ? REALLY_LOWEST : sustain) * SUSTAIN_STEP;
    } else if (operator->stage == SUSTAIN && operator->settings & STAYS)
        return;
    operator->envelope -= steps(whole_rate(operator, voice, rate));
    if (operator->envelope <= end) {
        operator->envelope = end;
        if (operator->stage == DECAY)
            operator->stage = SUSTAIN;
    }
}

static void press_key(Voice *voice, bool down)
{
    enum { AT_ONCE = 60 };

    for (int n = 0; n < 2; n++) {
        Operator *operator = &voice->operators[n];

        if (down) {
            operator->phase = 0;
            operator->stage = ATTACK;
            if (whole_rate(operator, voice, operator->attack_decay >> 4) == AT_ONCE)
                operator->envelope = LOUDEST;
        } else
            operator->stage = RELEASE;
    }
}

/* Up to 1 decibel, 3.7 times a second */
static int tremolo(void)
{
    enum { WHOLE = 210, STEP = 64 };
    const int part = (int)(now / STEP % WHOLE);

    return (part < WHOLE / 2 ? part : WHOLE - part) / 16;
}

/* Up to 7 cents, 6 times a second */
static int vibrato(int pitch)
{
    const int part = now >> 10 & 7, change = part % 4 == 0 ? 0 : part % 2 ? pitch >> 9 : pitch >> 8;

    return part < 4 ? change : -change;
}

/* Tables 3-3 to 3-5: the envelope, the level, and that high notes can be quieter */
static int attenuation(const Operator *operator, const Voice *voice)
{
    static const uint8_t highest_octave[16] = { 0, 24, 32, 37, 40, 43, 45, 47, 48, 50, 51, 52, 53, 54, 55, 56 };
    static const uint8_t factors[4] = { 0, 2, 1, 4 };
    const int octave = voice->pitch >> 10 & 7, high = highest_octave[voice->pitch >> 6 & 0xF] - 8 * (7 - octave);
    int sum = LOUDEST - operator->envelope + (operator->level & 0x3F) * 4;

    if (high > 0)
        sum += high * factors[operator->level >> 6];
    if (operator->settings & TREMOLO)
        sum += tremolo();
    return sum < LOUDEST ? sum : LOUDEST;
}

/* The chip cannot multiply, so it adds logarithms. 256 are half of the volume. One table has them for a quarter of a sine,
 * the other one leads back. */
static int sine[256], power[256];

static void tables_make(void)
{
    static const double PI = 3.14159265358979;

    for (int i = 0; i < 256; i++) {
        sine[i] = (int)lround(-log2(sin((i + .5) * PI / 512)) * 256);
        power[i] = (int)lround((exp2(i / 256.) - 1) * 1024);
    }
}

/* Table 3-10. The highest value is 4084; a period of the wave has 1024 places. */
static int wave(int form, int place, int quieter)
{
    enum { SINE, HALF_SINE, HILLS, QUARTERS };
    const bool falls = place & 0x100, below = place & 0x200;
    int logarithm, value;

    if ((form == HALF_SINE && below) || (form == QUARTERS && falls))
        return 0;
    logarithm = sine[falls ? ~place & 0xFF : place & 0xFF] + quieter * 8;
    value = (power[~logarithm & 0xFF] + 1024) * 2 >> (logarithm >> 8);
    return form == SINE && below ? -value : value;
}

static int next(Operator *operator, const Voice *voice, int bent)
{
    static const uint8_t twice_multiple[16] = { 1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30 };   /* table 3-1 */
    const int octave = voice->pitch >> 10 & 7;
    const int result = wave(operator->form, (int)(operator->phase >> 11) + bent, attenuation(operator, voice));
    int pitch = voice->pitch & 0x3FF;

    if (operator->settings & VIBRATO)
        pitch += vibrato(pitch);
    operator->phase += ((uint32_t)pitch << octave) * twice_multiple[operator->settings & MULTIPLE];
    move_envelope(operator, voice);
    return result;
}

/* Page 19. The first operator also bends its own wave, with the middle of its last two samples. The second one always gets
 * a sample that is one too old; the later chips of Yamaha do not do that. */
static int next_of_voice(Voice *voice)
{
    enum { SIDE_BY_SIDE = 1 };
    const int feedback = voice->connection >> 1 & 7, before = voice->last[1];
    const int bent = feedback ? (voice->last[0] + before) * (1 << feedback) / 512 : 0;

    voice->last[0] = before;
    voice->last[1] = next(&voice->operators[0], voice, bent);
    if (voice->connection & SIDE_BY_SIDE)
        return before + next(&voice->operators[1], voice, 0);
    return next(&voice->operators[1], voice, before);
}

float adlib_chip_sample(void)
{
    enum { HIGHEST = 4084 };
    int sum = 0;

    if (power[1] == 0)
        tables_make();
    for (int n = 0; n < VOICE_COUNT; n++)
        sum += next_of_voice(&voices[n]);
    now++;
    return (float)sum / HIGHEST;
}

void adlib_chip_choose(uint8_t number)
{
    chosen = number;
}

/* The operators are in 3 rows of 6 in the registers: the first ones of 3 voices, and then the second ones. */
void adlib_chip_write(uint8_t value)
{
    enum { KEY = 0x2000 };
    const int row = chosen >> 3 & 3, column = chosen & 7, number = chosen & 0xF;
    const bool is_operator = row < 3 && column < 6;
    Operator *operator = is_operator ? &voices[row * 3 + column % 3].operators[column / 3] : NULL;
    Voice *voice = number < VOICE_COUNT ? &voices[number] : NULL;
    uint16_t before;

    if (operator && chosen >> 5 == 1)
        operator->settings = value;
    else if (operator && chosen >> 5 == 2)
        operator->level = value;
    else if (operator && chosen >> 5 == 3)
        operator->attack_decay = value;
    else if (operator && chosen >> 5 == 4)
        operator->sustain_release = value;
    else if (operator && chosen >> 5 == 7)
        operator->form = value & 3;
    else if (voice && chosen >> 4 == 0xA)
        voice->pitch = (voice->pitch & 0xFF00) | value;
    else if (voice && chosen >> 4 == 0xB) {
        before = voice->pitch;
        voice->pitch = (uint16_t)((before & 0xFF) | value << 8);
        if ((before ^ voice->pitch) & KEY)
            press_key(voice, voice->pitch & KEY);
    } else if (voice && chosen >> 4 == 0xC)
        voice->connection = value;
}
