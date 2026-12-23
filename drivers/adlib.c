/* The sound driver for the AdLib card: nine voices, each of them made of two waves.
 * original: adlib:03e8-097a. random_number, which nothing calls, is not here, and neither are the loops that gave the
 * chip some time after every byte. */
#include "drivers.h"

enum { CHIP_REGISTER = 0x388, CHIP_VALUE = 0x389 };     /* ports */
enum {                                  /* places in the file of the driver */
    NOTE_PITCHES = 0x14, RESET_REGISTERS = 0xD6, SILENT_REGISTERS = 0x13B, INSTRUMENT_NUMBERS = 0x14F,
    INSTRUMENTS = 0x167, FIRST_WAVES = 0x34A, SECOND_WAVES = 0x353, DRUM_NOTES = 0x380, DRUM_PITCHES = 0x389,
    DRUM_INSTRUMENTS = 0x392
};
enum {                                  /* registers of the chip: one for each wave, or for each voice */
    WAVE_SETTINGS = 0x20, WAVE_LEVEL = 0x40, WAVE_ATTACK = 0x60, WAVE_RELEASE = 0x80, PITCH_LOW = 0xA0, PITCH_HIGH = 0xB0,
    VOICE_CONNECTION = 0xC0, WAVE_FORM = 0xE0
};
enum { KEY_DOWN = 0x20 };               /* in PITCH_HIGH, above 3 bits for the octave and 2 of the pitch */
enum { VOICE_COUNT = 9, DRUMS = 9 };    /* DRUMS is a channel */

typedef struct {
    uint8_t channel;                    /* that it plays */
    uint8_t shift;                      /* how much higher or lower */
    bool on;
    uint8_t note;
    uint16_t pitch;                     /* as in the registers */
    uint16_t age;                       /* ticks since the note began */
    uint8_t level;                      /* of the second wave, the one that is heard; the higher, the quieter */
} Voice;

static Song song;
static Voice voices[VOICE_COUNT];
static bool sound_is_on = true;

static void chip_write(int number, int value)
{
    port_write(CHIP_REGISTER, (uint8_t)number);
    port_write(CHIP_VALUE, (uint8_t)value);
}

/* adlib:0929 */
static void reset(void)
{
    enum { RESET_COUNT = 101, WAVE_COUNT = 18, SILENT = 0x3F };

    chip_write(1, 0x20);                /* the waves may have other forms than a sine */
    chip_write(4, 0xE0);                /* no timers */
    for (int n = RESET_COUNT - 1; n >= 0; n--)
        chip_write(driver_file[RESET_REGISTERS + n], 0);
    for (int n = WAVE_COUNT - 1; n >= 0; n--)
        chip_write(driver_file[SILENT_REGISTERS + n], SILENT);
}

/* adlib:07fb. An instrument has 12 bytes: four for each wave, the connection of the two, the shift, and their forms. */
static void set_instrument(int number, uint8_t instrument)
{
    const uint8_t index = (uint8_t)(driver_file[INSTRUMENT_NUMBERS + instrument] * 2);
    const uint8_t waves[2] = { driver_file[FIRST_WAVES + number], driver_file[SECOND_WAVES + number] };
    uint16_t place = driver_word(INSTRUMENTS + index);

    for (int n = 0; n < 2; n++) {
        chip_write(WAVE_SETTINGS + waves[n], driver_file[place++]);
        voices[number].level = driver_file[place++];
        chip_write(WAVE_LEVEL + waves[n], voices[number].level);
        chip_write(WAVE_ATTACK + waves[n], driver_file[place++]);
        chip_write(WAVE_RELEASE + waves[n], driver_file[place++]);
    }
    chip_write(VOICE_CONNECTION + number, driver_file[place++]);
    voices[number].shift = driver_file[place++];
    chip_write(WAVE_FORM + waves[0], driver_file[place++]);
    chip_write(WAVE_FORM + waves[1], driver_file[place]);
}

/* adlib:0403. The song says which channels the voices play. */
static void play(const uint8_t *bytes)
{
    song_begin(&song, bytes);
    reset();
    for (int n = 0; n < VOICE_COUNT; n++) {
        voices[n].channel = bytes[0x22 + n];
        voices[n].on = false;
        voices[n].note = 0;
        voices[n].age = 0;
        if (voices[n].channel == DRUMS)
            set_instrument(n, driver_file[DRUM_INSTRUMENTS + n]);
    }
}

/* adlib:0470 */
static void stop(void)
{
    song.playing = false;
    reset();
}

/* adlib:047b */
static void turn_sound_on(void)
{
    sound_is_on = true;
}

/* adlib:0483 */
static void turn_sound_off(void)
{
    sound_is_on = false;
    for (int n = 0; n < VOICE_COUNT; n++)
        chip_write(PITCH_HIGH + n, 0);
}

static uint16_t note_pitch(int note)
{
    return driver_word(NOTE_PITCHES + (uint8_t)(note * 2));
}

/* adlib:073f */
static void set_pitch(int number, uint16_t pitch, bool key_down)
{
    chip_write(PITCH_LOW + number, pitch & 0xFF);
    voices[number].pitch = key_down && sound_is_on ? pitch | KEY_DOWN << 8 : pitch;
    chip_write(PITCH_HIGH + number, voices[number].pitch >> 8);
}

/* The other half of adlib:073f. Without sound, the voice counts as on, but no key goes down. */
static void begin_note(int number, uint8_t note, uint16_t pitch, uint8_t strength)
{
    voices[number].on = true;
    voices[number].note = note;
    if (sound_is_on)
        chip_write(WAVE_LEVEL + driver_file[SECOND_WAVES + number], voices[number].level - strength / 4);
    set_pitch(number, pitch, true);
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
    if (oldest >= 0) {
        set_pitch(oldest, 0, false);
        voices[oldest].age = 0;
    }
    return oldest;
}

/* Every drum has a voice of its own. */
static void play_drum(uint8_t note, uint8_t strength)
{
    for (int n = 0; n < VOICE_COUNT; n++)
        if (voices[n].channel == DRUMS && driver_file[DRUM_NOTES + n] == note) {
            begin_note(n, note, note_pitch(driver_file[DRUM_PITCHES + n]), strength);
            return;
        }
}

/* The tone fades away as the instrument says. */
static void end_note(uint8_t channel, uint8_t note)
{
    for (int n = 0; n < VOICE_COUNT; n++)
        if (voices[n].channel == channel && voices[n].note == note) {
            if (channel == DRUMS)
                note = driver_file[DRUM_PITCHES + n];
            voices[n].on = false;
            voices[n].note = 0;
            voices[n].age = 0;
            set_pitch(n, note_pitch(note + voices[n].shift), false);
            return;
        }
}

/* adlib:07a3. The middle is 2000h. Original quirk: if the sound went off while this note played, the key goes down
 * again. */
static void bend(int number, uint16_t value)
{
    enum { PITCH = 0x3FF, OTHERS = 0xFC };
    const uint16_t pitch = voices[number].pitch, bent = (uint16_t)((uint32_t)(pitch & PITCH) * value >> 13);

    chip_write(PITCH_LOW + number, bent & 0xFF);
    chip_write(PITCH_HIGH + number, bent >> 8 | (pitch >> 8 & OTHERS));
}

/* Original quirk: a bend leaves `ignored` as it was. After an event that the driver does not know, a second bend in a
 * row is ignored. No song does this. */
static void play_event(const uint8_t *values)
{
    int voice;

    switch (song.kind) {
    case BEND:
        for (int n = 0; n < VOICE_COUNT; n++)
            if (voices[n].channel == song.channel && voices[n].on)
                bend(n, (uint16_t)(values[0] | (values[1] & 1) << 7 | values[1] >> 1 << 8));
        return;
    case INSTRUMENT:
        if (song.channel != DRUMS)
            for (int n = 0; n < VOICE_COUNT; n++)
                if (voices[n].channel == song.channel)
                    set_instrument(n, values[0]);
        break;
    case NOTE_ON:
        if (values[1] == 0)             /* a note without strength ends */
            end_note(song.channel, values[0]);
        else if (song.channel == DRUMS)
            play_drum(values[0], values[1]);
        else {
            voice = choose_voice(song.channel);
            if (voice >= 0)
                begin_note(voice, values[0], note_pitch(values[0] + voices[voice].shift), values[1]);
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

/* adlib:04a9. Notes that a song has not ended when it is over go on. */
static void tick(void)
{
    if (!song.playing)
        return;
    for (int n = 0; n < VOICE_COUNT; n++)
        if (voices[n].on)
            voices[n].age++;
    song_tick(&song, play_event);
}

const SoundDriver adlib_driver = { play, stop, turn_sound_on, turn_sound_off, tick };
