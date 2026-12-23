/* The sound drivers. In the original, each of them was a program of its own, which the game loaded from CENT.DAT and
 * called at every tick of the timer. Now the code is here, from src/asm of centurion-decomp. The notes, instruments and drums are still
 * read from that file of the player's copy. */
#ifndef DRIVERS_H
#define DRIVERS_H

#include "../machine.h"

typedef struct {
    void (*play)(const uint8_t *song);
    void (*stop)(void);
    void (*turn_sound_on)(void);
    void (*turn_sound_off)(void);
    void (*tick)(void);
} SoundDriver;

extern const SoundDriver speaker_driver, adlib_driver, roland_driver, tandy_driver;

/* ---- drivers.c */
extern uint8_t driver_file[0x10000];    /* a place in it is an offset in the original, so it cannot be outside */
uint16_t driver_word(uint16_t place);

/* ---- song.c. A song is almost a MIDI file: events, each one followed by the number of ticks until the next. All
 * drivers of the original have this part. */
enum { NOTE_OFF = 0x80, NOTE_ON = 0x90, INSTRUMENT = 0xC0, PRESSURE = 0xD0, BEND = 0xE0 };      /* kinds of events */

typedef struct {
    const uint8_t *bytes;               /* 64 KB */
    uint16_t start, position;
    uint8_t kind, channel;              /* of the last event. The next one can leave them out, if they are the same */
    bool left_out;                      /* the last one has done that */
    uint8_t ticks_to_wait;
    uint8_t value_count;
    bool ignored;                       /* the driver does not know the last kind of event */
    bool playing;
} Song;

void song_begin(Song *song, const uint8_t *bytes);
bool song_tick(Song *song, void (*play_event)(const uint8_t *values));     /* false if it is over */

#endif
