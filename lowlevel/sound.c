#include "../game/game.h"

/* 0:072e - Start a sound that has been loaded; NULL = none. */
void sound_start(const uint8_t *sound)
{
    if (sound_present && sound)
        sound_driver_start(sound, large_block_rest(sound));
}

/* 0:074b */
void sound_silence(void)
{
    if (sound_present)
        sound_driver_stop();
}
