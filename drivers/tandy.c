/* The sound driver for the sound chip of the Tandy 1000: three voices with a tone and one with noise, for the drums.
 * original: tandy:021d-06af. set_period_older, which nothing calls, is not here. */
#include "drivers.h"

enum { CHIP = 0xC0 };                   /* port */
enum {                                  /* places in the file of the driver */
    NOTE_PERIODS = 0x18, INSTRUMENT_NUMBERS = 0x7E, INSTRUMENTS = 0x96, PERIOD_COMMANDS = 0x1F3, VOLUME_COMMANDS = 0x1F7
};
enum { TONE_COUNT = 3, NOISE = 3, VOICE_COUNT = 4, DRUMS = 9 };            /* DRUMS is a channel */
enum { SILENCE = 0xF, LONGEST_PERIOD = 0x3FF };

typedef struct {
    uint8_t channel;                    /* that it plays */
    uint8_t shift;                      /* how much higher or lower */
    bool on;
    uint8_t note;
    uint16_t period;                    /* the higher, the lower the tone */
    uint16_t age;                       /* ticks since the note began */
    bool bent;                          /* in this tick, by an event */
    /* the instrument. `volumes` and `vibrato` are places in the file of the driver */
    uint16_t volumes;                   /* one after the other, until FF; 0 is loud, 15 silent */
    uint8_t first_volume;
    uint8_t volume_ticks;               /* how long each one lasts */
    uint16_t vibrato;                   /* steps up and down, until 80; then again */
    uint8_t vibrato_divisor;            /* a step is this part of the period; 0 = no vibrato */
    /* how far the note is */
    bool volume_changes;
    uint8_t ticks_left;
    uint16_t volume_position, vibrato_position;
} Voice;

static Song song;
static Voice voices[VOICE_COUNT];
static bool sound_is_on = true;
static uint16_t last_period;            /* in this tick */

static void all_silent(void)
{
    static const uint8_t commands[VOICE_COUNT] = { 0x9F, 0xBF, 0xDF, 0xFF };

    for (int n = 0; n < VOICE_COUNT; n++)
        port_write(CHIP, commands[n]);
}

static void set_volume(int number, uint8_t volume)
{
    port_write(CHIP, volume | driver_file[VOLUME_COMMANDS + number]);
}

/* tandy:05ce */
static void set_period(int number, uint16_t period)
{
    port_write(CHIP, (period & 0xF) | driver_file[PERIOD_COMMANDS + number]);
    port_write(CHIP, period >> 4 & 0x3F);
}

/* tandy:0238. The song says which channels the voices play. */
static void play(const uint8_t *bytes)
{
    song_begin(&song, bytes);
    for (int n = 0; n < VOICE_COUNT; n++) {
        voices[n].channel = bytes[0x43 + n];
        voices[n].shift = bytes[0x47 + n];
        voices[n].on = voices[n].bent = voices[n].volume_changes = false;
        voices[n].note = voices[n].vibrato_divisor = 0;
        voices[n].age = 0;
    }
    all_silent();
}

/* tandy:02ac */
static void stop(void)
{
    song.playing = false;
    all_silent();
}

/* tandy:02c4 */
static void turn_sound_on(void)
{
    sound_is_on = true;
}

/* tandy:02cc */
static void turn_sound_off(void)
{
    sound_is_on = false;
    for (int n = 0; n < VOICE_COUNT; n++)
        voices[n].volume_changes = false;
    all_silent();
}

/* tandy:05ec */
static void set_instrument(Voice *voice, uint8_t number)
{
    const uint16_t instrument = driver_word(INSTRUMENTS + (uint8_t)(driver_file[INSTRUMENT_NUMBERS + number] * 2));

    voice->volumes = driver_word(instrument);
    voice->volume_ticks = driver_file[(uint16_t)(voice->volumes - 1)];
    voice->first_volume = driver_file[voice->volumes];
    voice->vibrato = driver_word(instrument + 2);
    voice->vibrato_divisor = driver_file[(uint16_t)(instrument + 4)];
}

/* tandy:0622. The middle is 2000h. */
static void bend(int number, uint16_t value)
{
    voices[number].bent = true;
    if (value == 0)                     /* the original would stop here with an error. No song does this */
        return;
    last_period = (uint16_t)((uint32_t)voices[number].period * 0x2000 / value);
    set_period(number, last_period);
}

static void begin_volume(int number)
{
    Voice *voice = &voices[number];

    voice->ticks_left = voice->volume_ticks;
    voice->volume_changes = sound_is_on;
    set_volume(number, sound_is_on ? voice->first_volume : SILENCE);
    voice->volume_position = voice->volumes;
    voice->vibrato_position = voice->vibrato;
    voice->period = last_period;
}

static void begin_note(int number, uint8_t note)
{
    enum { HIGHEST = 50, OCTAVE = 12 };
    int8_t pitch = (int8_t)(note + voices[number].shift);

    voices[number].on = true;
    voices[number].note = note;
    while (pitch < 0)
        pitch += OCTAVE;
    while (pitch > HIGHEST)
        pitch -= OCTAVE;
    last_period = driver_word(NOTE_PERIODS + pitch * 2);
    set_period(number, last_period);
    begin_volume(number);
}

/* A free voice of the channel, or the one whose note is the oldest. Notes that began in this tick stay, so there may be
 * none: -1. */
static int choose_voice(uint8_t channel)
{
    uint16_t age = 0;
    int oldest = -1;

    for (int n = 0; n < VOICE_COUNT; n++)
        if (voices[n].channel == channel && !voices[n].on)
            return n;
    for (int n = 0; n < VOICE_COUNT; n++)
        if (voices[n].channel == channel && voices[n].age > age) {
            age = voices[n].age;
            oldest = n;
        }
    if (oldest >= 0)
        voices[oldest].age = 0;
    return oldest;
}

/* Only two drums. The noise has no period; the original remembers a number for it that is left over. */
static void play_drum(uint8_t note)
{
    enum { BASS_DRUM = 36, SNARE_DRUM = 38 };
    uint8_t instrument, noise;

    if (note == BASS_DRUM) {
        instrument = 17;
        noise = 0xE6;
    } else if (note == SNARE_DRUM) {
        instrument = 23;
        noise = 0xE4;
    } else
        return;
    set_instrument(&voices[NOISE], instrument);
    port_write(CHIP, noise);
    last_period = (last_period & 0xFF00) | instrument;
    begin_volume(NOISE);
}

static void end_note(uint8_t channel, uint8_t note)
{
    for (int n = 0; n < VOICE_COUNT; n++)
        if (voices[n].channel == channel && voices[n].note == note) {
            voices[n].on = voices[n].volume_changes = false;
            voices[n].note = 0;
            voices[n].age = 0;
            set_volume(n, SILENCE);
            return;
        }
}

/* Original quirk: a bend leaves `ignored` as it was. After an event that the driver does not know, a second bend in a
 * row is ignored. No song does this. */
static void play_event(const uint8_t *values)
{
    int voice;

    switch (song.kind) {
    case BEND:
        for (int n = 0; n < TONE_COUNT; n++)
            if (voices[n].channel == song.channel && voices[n].on)
                bend(n, (uint16_t)(values[0] | (values[1] & 1) << 7 | values[1] >> 1 << 8));
        return;
    case INSTRUMENT:
        if (song.channel != DRUMS)
            for (int n = 0; n < VOICE_COUNT; n++)
                if (voices[n].channel == song.channel)
                    set_instrument(&voices[n], values[0]);
        break;
    case NOTE_ON:
        if (values[1] == 0)             /* a note without strength ends */
            end_note(song.channel, values[0]);
        else if (song.channel == DRUMS)
            play_drum(values[0]);
        else {
            voice = choose_voice(song.channel);
            if (voice >= 0)
                begin_note(voice, values[0]);
        }
        break;
    case NOTE_OFF:
        end_note(song.channel, values[0]);
        break;
    default:
        song.ignored = true;
        return;
    }
    song.ignored = false;
}

/* tandy:063d, the first half */
static void change_volume(int number)
{
    enum { END = 0xFF };
    Voice *voice = &voices[number];
    uint8_t volume;

    if (!voice->volume_changes || --voice->ticks_left)
        return;
    voice->ticks_left = voice->volume_ticks;
    volume = driver_file[voice->volume_position];
    if (volume != END) {
        voice->volume_position++;
        set_volume(number, volume);
    }
}

/* tandy:063d, the second half */
static void change_period(int number)
{
    enum { END = 0x80 };
    Voice *voice = &voices[number];
    uint16_t period;
    uint8_t step;

    if (voice->vibrato_divisor == 0 || voice->bent)
        return;
    step = driver_file[voice->vibrato_position];
    if (step == END) {
        voice->vibrato_position = voice->vibrato;
        step = driver_file[voice->vibrato_position];
    }
    voice->vibrato_position++;
    period = (uint16_t)(voice->period + (int8_t)(voice->period / voice->vibrato_divisor) * (int8_t)step);
    set_period(number, period < LONGEST_PERIOD ? period : LONGEST_PERIOD);
}

/* tandy:02e8 */
static void tick(void)
{
    if (!song.playing)
        return;
    last_period = 0;
    if (!song_tick(&song, play_event)) {
        all_silent();
        return;
    }
    for (int n = 0; n < VOICE_COUNT; n++) {
        change_volume(n);
        change_period(n);
        voices[n].bent = false;
        if (voices[n].on)
            voices[n].age++;
    }
}

const SoundDriver tandy_driver = { play, stop, turn_sound_on, turn_sound_off, tick };
