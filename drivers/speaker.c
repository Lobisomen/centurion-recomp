/* The sound driver for the loudspeaker of the PC. It plays a single channel of the song, one note at a time.
 * original: speaker:00f3-02da */
#include "drivers.h"

enum { COUNTER = 0x42, COUNTER_CONTROL = 0x43, SWITCHES = 0x61 };          /* ports */
enum { NOTE_COUNTS = 0x14, PLAYED_CHANNEL = 0xD4, NOTE_SHIFT = 0xD5 };      /* places in the file of the driver */

static Song song;
static bool sound_is_on = true;

static void speaker_on(void)
{
    port_write(SWITCHES, port_read(SWITCHES) | 3);
}

static void speaker_off(void)
{
    port_write(SWITCHES, port_read(SWITCHES) & 0xFC);
}

/* The counter counts down from this number 1,193,182 times a second, and the loudspeaker swings once each time. */
static void set_count(uint16_t count)
{
    port_write(COUNTER, (uint8_t)count);
    port_write(COUNTER, count >> 8);
}

/* speaker:010e. The song says which channel belongs to the loudspeaker, and how much higher or lower it plays. */
static void play(const uint8_t *bytes)
{
    song_begin(&song, bytes);
    driver_file[PLAYED_CHANNEL] = bytes[0x4B];
    driver_file[NOTE_SHIFT] = bytes[0x4C];
    speaker_on();
    speaker_off();
    port_write(COUNTER_CONTROL, 0xB6);
    set_count(2);
}

/* speaker:0166 */
static void stop(void)
{
    song.playing = false;
    speaker_off();
}

/* speaker:0174 */
static void turn_sound_on(void)
{
    sound_is_on = true;
}

/* speaker:017c */
static void turn_sound_off(void)
{
    sound_is_on = false;
    speaker_off();
}

/* Original quirk: the title song has one note that is higher than the last one in the table. It gets the number behind
 * the table, which is the channel and the shift. Nobody can hear that tone. */
static void play_event(const uint8_t *values)
{
    song.ignored = song.kind != NOTE_ON && song.kind != NOTE_OFF && song.kind != INSTRUMENT;
    if (song.channel != driver_file[PLAYED_CHANNEL] || (song.kind != NOTE_ON && song.kind != NOTE_OFF))
        return;
    if (song.kind == NOTE_OFF || values[1] == 0 || !sound_is_on)           /* a note without strength ends */
        speaker_off();
    else {
        speaker_on();
        set_count(driver_word(NOTE_COUNTS + (uint8_t)((values[0] + driver_file[NOTE_SHIFT]) * 2)));
    }
}

/* speaker:018a */
static void tick(void)
{
    if (song.playing && !song_tick(&song, play_event))
        speaker_off();
}

const SoundDriver speaker_driver = { play, stop, turn_sound_on, turn_sound_off, tick };
