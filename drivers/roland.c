/* The sound driver for the Roland MT-32 and LAPC-1. A Roland knows by itself how instruments sound, so this driver only
 * hands the song on, as MIDI messages to the MPU-401: the card between the PC and the Roland.
 * original: roland:0094-0374. random_number, which nothing calls, is not here. */
#include "drivers.h"

enum { CARD_BYTES = 0x330, CARD_COMMANDS = 0x331 };     /* ports. The second one also gives the state of the card: */
enum { BUSY = 0x40, NOTHING_TO_READ = 0x80 };
enum { RESET = 0xFF, SEND_MESSAGE = 0xD0, SEND_SYSTEM_MESSAGE = 0xDF, ANSWER = 0xFE };  /* commands; the card's answer */
enum { INSTRUMENT_NUMBERS = 0x14, SETTINGS = 0x2B, RESET_SETTINGS = 0x44 };     /* places in the file of the driver */
enum { PLAYED_CHANNELS = 2 };           /* place in a song: a 1 for each channel that the Roland plays */
enum { CHANNEL_COUNT = 10 };            /* a Roland has no more than these */
enum { CONTROL = 0xB0, ALL_NOTES_OFF = 123, HOLD_PEDAL = 64 };          /* MIDI: a kind of event, and two controls */

static Song song;
static bool sound_is_on = true;

/* roland:0315 */
static void send(int byte)
{
    while (port_read(CARD_COMMANDS) & BUSY)
        ;
    port_write(CARD_BYTES, (uint8_t)byte);
}

/* roland:02a2. Original quirk: after a wrong answer, it looks for the state at the other port. */
static void send_command(uint8_t command)
{
    uint16_t state = CARD_COMMANDS;

    while (port_read(CARD_COMMANDS) & BUSY)
        ;
    port_write(CARD_COMMANDS, command);
    do {
        while (port_read(state) & NOTHING_TO_READ)
            ;
        state = CARD_BYTES;
    } while (port_read(CARD_BYTES) != ANSWER);
}

/* roland:0364. A Roland needs some time for a system message. The original counts to 49152 here, and an AT with 8 MHz was
 * busy with that for 0.2 s. Now only the music waits, for as many ticks. */
static void wait_a_moment(void)
{
    midi_wait(15);
}

/* roland:0328. A message in the file of the driver is an address in the Roland, and the bytes that belong there. */
static void send_system_message(uint16_t place)
{
    enum { BEGIN = 0xF0, FROM_ROLAND = 0x41, DEVICE = 0x10, MT_32 = 0x16, WRITE = 0x12, END = 0xF7, END_IN_FILE = 0xFF };
    uint8_t sum = 0;

    send_command(SEND_SYSTEM_MESSAGE);
    send(BEGIN);
    send(FROM_ROLAND);
    send(DEVICE);
    send(MT_32);
    send(WRITE);
    for (; driver_file[place] != END_IN_FILE; place++) {
        sum += driver_file[place];
        send(driver_file[place]);
    }
    send(-sum & 0x7F);
    send(END);
    wait_a_moment();
}

/* roland:02c1. The settings are the reverb, how many voices each part of the Roland has for itself, and its channel. */
static void reset(void)
{
    enum { MIDDLE = 0x40 };

    send_command(RESET);
    send_system_message(RESET_SETTINGS);
    wait_a_moment();
    for (int channel = 0; channel < CHANNEL_COUNT; channel++) {
        send_command(SEND_MESSAGE);
        send(CONTROL | channel);
        send(ALL_NOTES_OFF);
        send(0);
        send(HOLD_PEDAL);
        send(0);
        send_command(SEND_MESSAGE);
        send(BEND | channel);
        send(0);
        send(MIDDLE);
    }
    send_system_message(SETTINGS);
}

/* roland:00af */
static void play(const uint8_t *bytes)
{
    song_begin(&song, bytes);
    reset();
}

/* roland:00fe */
static void stop(void)
{
    song.playing = false;
    reset();
}

/* roland:0109 */
static void turn_sound_on(void)
{
    sound_is_on = true;
}

/* roland:0111. Original quirk: the second command asks for a message that never comes. */
static void turn_sound_off(void)
{
    sound_is_on = false;
    for (int channel = 0; channel < CHANNEL_COUNT; channel++) {
        send_command(SEND_MESSAGE);
        send(CONTROL | channel);
        send(ALL_NOTES_OFF);
        send(0);
        send_command(SEND_MESSAGE);
    }
}

/* Without sound, notes end instead of beginning. What the song leaves out is left out here too.
 * Original quirk: an instrument keeps the number that it has in the song if its event has left out the kind. */
static void play_event(const uint8_t *values)
{
    song.ignored = song.kind == PRESSURE;
    if (song.ignored) {
        song.value_count = 1;
        return;
    }
    if (song.bytes[PLAYED_CHANNELS + song.channel] != 1)
        return;
    send_command(SEND_MESSAGE);
    if (!song.left_out)
        send((song.kind == NOTE_ON && !sound_is_on ? NOTE_OFF : song.kind) | song.channel);
    if (song.kind != INSTRUMENT) {
        send(values[0]);
        send(values[1]);
    } else
        send(song.left_out ? values[0] : driver_file[INSTRUMENT_NUMBERS + values[0]]);
}

/* roland:013d. Notes that a song has not ended when it is over go on. */
static void tick(void)
{
    if (song.playing)
        song_tick(&song, play_event);
}

const SoundDriver roland_driver = { play, stop, turn_sound_on, turn_sound_off, tick };
