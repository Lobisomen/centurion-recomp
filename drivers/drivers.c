/* The driver that is in use. The game and the thread of the sound both call it, so one of them has to wait for the
 * other; in the original, the drivers turned the interrupts off for that. */
#include "drivers.h"

#include <string.h>

uint8_t driver_file[0x10000];

static const SoundDriver *driver;

uint16_t driver_word(uint16_t place)
{
    return (uint16_t)(driver_file[place] | driver_file[(uint16_t)(place + 1)] << 8);
}

/* The numbers are those of sound_files. `file` is the driver of the original. */
bool sound_driver_use(uint16_t number, const uint8_t *file, size_t size)
{
    enum { SPEAKER = 17, ADLIB = 18, ROLAND = 19, TANDY = 20 };

    if (number == SPEAKER)
        driver = &speaker_driver;
    else if (number == ADLIB)
        driver = &adlib_driver;
    else if (number == ROLAND)
        driver = &roland_driver;
    else if (number == TANDY)
        driver = &tandy_driver;
    else
        return false;
    memcpy(driver_file, file, size < sizeof driver_file ? size : sizeof driver_file);
    return number == ROLAND ? midi_open() : sound_card_open();
}

/* The driver gets a copy, because the game frees the memory of a sound without a look at whether it is still playing.
 * In the original, that did no harm until something else came there. */
void sound_driver_start(const uint8_t *sound, size_t size)
{
    enum { LONGEST = 0x10000, READ_BEYOND = 2 };
    static uint8_t copy[LONGEST + READ_BEYOND];

    sound_card_lock();
    memset(copy, 0, sizeof copy);
    memcpy(copy, sound, size < LONGEST ? size : LONGEST);
    driver->play(copy);
    sound_card_unlock();
}

void sound_driver_stop(void)
{
    sound_card_lock();
    driver->stop();
    sound_card_unlock();
}

void sound_driver_switch(bool on)
{
    sound_card_lock();
    if (on)
        driver->turn_sound_on();
    else
        driver->turn_sound_off();
    sound_card_unlock();
}

void sound_driver_tick(void)
{
    driver->tick();
}
