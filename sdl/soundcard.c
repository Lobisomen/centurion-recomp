/* The sound goes out through SDL, which asks for more of it in a thread of its own. So the music goes on while the game
 * loads something or somebody holds the window with the mouse. The Roland has another way out, see midi.c. */
#include "pc.h"
#include "../chips/chips.h"

static SDL_AudioStream *card;

static void SDLCALL more_sound(void *unused, SDL_AudioStream *stream, int bytes, int all_bytes)
{
    enum { SIZE = sizeof(float) };
    float samples[512];
    int left = (bytes + SIZE - 1) / SIZE, count;

    (void)unused;
    (void)all_bytes;
    for (; left > 0; left -= count) {
        count = SDL_min(left, (int)SDL_arraysize(samples));
        sound_make(samples, count, sound_driver_tick);
        SDL_PutAudioStreamData(stream, samples, count * SIZE);
    }
}

/* The square makes ten steps that sound equally large. */
void sound_volume(int percent)
{
    float part = (float)percent / 100;

    if (card)
        SDL_SetAudioStreamGain(card, part * part);
    midi_volume(percent);
}

bool sound_card_open(void)
{
    const SDL_AudioSpec form = { SDL_AUDIO_F32, 1, SOUND_RATE };

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        return false;
    card = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &form, more_sound, NULL);
    sound_volume(settings.volume);
    return card && SDL_ResumeAudioStreamDevice(card);
}

/* One of the two ways out is not there. SDL does not mind that. */
void sound_card_lock(void)
{
    SDL_LockAudioStream(card);
    SDL_LockMutex(midi_lock);
}

void sound_card_unlock(void)
{
    SDL_UnlockMutex(midi_lock);
    SDL_UnlockAudioStream(card);
}

/* Its chip is in the folder `chips`, so the card is always there. -1 is what the original says when it finds one. */
int16_t adlib_detect(void)
{
    return -1;
}
