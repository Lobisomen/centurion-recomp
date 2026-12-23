/* The chips that made the sound, as the drivers see them: ports to write to. This folder is not from the original, which
 * had the real ones. */
#ifndef CHIPS_H
#define CHIPS_H

#include "../machine.h"

enum { SOUND_RATE = 48000 };            /* samples in a second */

/* ports.c. The next samples, from -1 to 1. It calls `tick` whenever the timer of the PC would have ticked. */
void sound_make(float *samples, int count, void (*tick)(void));

/* mpu401.c. A Roland makes its sound by itself. This has to be called at every tick; it sends MIDI messages through the
 * cable, to a `roland` or to something else. */
enum { LONGEST_MIDI_MESSAGE = 64 };
void midi_tick(void (*send)(const uint8_t *bytes, int size), bool roland, void (*tick)(void));

/* ---- Only for this folder. Every chip is asked for its level more often than there are samples, because its waves have
 * steps that do not care about the samples; ports.c makes one sample out of several levels. */
enum { LEVEL_RATE = 4 * SOUND_RATE };

/* A signal that is either high or low. When the time that is `left` has passed, `next` decides how it goes on. The time
 * is counted in parts of a second that make both a beat of the chip's clock and a level a whole number of them: a beat
 * has LEVEL_RATE parts, and a level has as many as there are beats in a second. */
typedef struct Wave {
    uint64_t left;
    bool high;
    void (*next)(struct Wave *wave);
} Wave;

float wave_level(Wave *wave, uint32_t clock);   /* which share of the next level's time it is high, from 0 to 1 */

/* speaker.c */
uint8_t speaker_switches(void);
void speaker_switches_write(uint8_t value);
void speaker_control_write(void);
void speaker_count_write(uint8_t value);
float speaker_level(void);

/* tandy.c */
void tandy_chip_write(uint8_t value);
float tandy_chip_level(void);

/* adlib.c. This chip has samples of its own, 49716 in a second. */
enum { ADLIB_CLOCK = 3579545, ADLIB_BEATS = 72 };       /* one in so many beats of its clock */
void adlib_chip_choose(uint8_t number);                 /* the register for adlib_chip_write */
void adlib_chip_write(uint8_t value);
float adlib_chip_sample(void);

/* mpu401.c */
uint8_t mpu401_state(void);
uint8_t mpu401_read(void);
void mpu401_command(uint8_t command);
void mpu401_write(uint8_t byte);

#endif
