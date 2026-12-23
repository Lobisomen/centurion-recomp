/* The way out for the music of the Roland: the MIDI outputs of Windows, because SDL has nothing for that. The music has a
 * thread of its own here too, which has to keep the time by itself. */
#include "pc.h"
#include "../chips/chips.h"

#include <windows.h>
#include <mmsystem.h>

SDL_Mutex *midi_lock;

static HMIDIOUT output;
static bool is_roland;
static SDL_Thread *thread;
static SDL_AtomicInt closing;

/* A system message has to stay where it is until Windows has sent it. The driver always waits long enough, so the last one
 * is only still there if the output does not work any more. */
static void send_system_message(const uint8_t *bytes, int size)
{
    static char copy[LONGEST_MIDI_MESSAGE];
    static MIDIHDR header;

    if (midiOutUnprepareHeader(output, &header, sizeof header) == MIDIERR_STILLPLAYING)
        return;
    SDL_memcpy(copy, bytes, (size_t)size);
    header = (MIDIHDR){ .lpData = copy, .dwBufferLength = (DWORD)size, .dwBytesRecorded = (DWORD)size };
    if (midiOutPrepareHeader(output, &header, sizeof header) == MMSYSERR_NOERROR)
        midiOutLongMsg(output, &header, sizeof header);
}

/* ---- The volume. A Roland has one for everything. Other instruments only have one for each channel, which the songs change
 * too, so they get a part of what the song wants. */

enum { CHANNELS = 16, CONTROL = 0xB0, VOLUME = 7, USUAL = 100, HIGHEST = 0x80 };

static SDL_AtomicInt volume = { 100 };
static int volume_sent = USUAL;
static int volume_waits;                        /* ticks until it can be sent again */
static uint8_t wanted[CHANNELS] = { [0 ... CHANNELS - 1] = USUAL };

static void send_channel_volume(int channel, int percent)
{
    midiOutShortMsg(output, (DWORD)(CONTROL | channel | VOLUME << 8 | wanted[channel] * percent / 100 << 16));
}

static void send_volume(int percent)
{
    /* "Write data" for a Roland MT-32: the address of its master volume, the value, and what makes the sum 0 */
    static char to_roland[] = { (char)0xF0, 0x41, 0x10, 0x16, 0x12, 0x10, 0x00, 0x16, 0, 0, (char)0xF7 };
    static MIDIHDR header = { .lpData = to_roland, .dwBufferLength = sizeof to_roland, .dwBytesRecorded = sizeof to_roland };

    if (!is_roland)
        for (int channel = 0; channel < CHANNELS; channel++)
            send_channel_volume(channel, percent);
    else {
        if (midiOutUnprepareHeader(output, &header, sizeof header) == MIDIERR_STILLPLAYING)
            return;                             /* the next tick tries it again */
        header.dwFlags = 0;
        to_roland[8] = (char)percent;
        to_roland[9] = (char)((HIGHEST - (0x10 + 0x16 + percent) % HIGHEST) % HIGHEST);
        if (midiOutPrepareHeader(output, &header, sizeof header) == MMSYSERR_NOERROR)
            midiOutLongMsg(output, &header, sizeof header);
    }
    volume_sent = percent;
}

void midi_volume(int percent)
{
    SDL_SetAtomicInt(&volume, percent);
}

/* The driver resets the Roland before and after every song, which also brings back its usual volume. */
static void send_message(const uint8_t *bytes, int size)
{
    enum { SYSTEM_MESSAGE = 0xF0, ADDRESS = 5, RESET = 0x7F };
    enum { BETWEEN_SETTINGS_AND_SONG = 38 };    /* see reset and wait_a_moment in drivers/roland.c */

    if (bytes[0] == SYSTEM_MESSAGE) {
        send_system_message(bytes, size);
        if (size > ADDRESS && bytes[ADDRESS] == RESET) {
            volume_sent = USUAL;
            volume_waits = BETWEEN_SETTINGS_AND_SONG;
        }
    } else if (!is_roland && (bytes[0] & 0xF0) == CONTROL && bytes[1] == VOLUME) {
        wanted[bytes[0] % CHANNELS] = bytes[2];
        send_channel_volume(bytes[0] % CHANNELS, volume_sent);
    } else
        midiOutShortMsg(output, (DWORD)(bytes[0] | bytes[1] << 8 | (size > 2 ? bytes[2] << 16 : 0)));
}

static int SDLCALL keep_time(void *unused)
{
    static const uint64_t TICK = TIMER_TICK * SDL_NS_PER_SECOND / TIMER_CLOCK, LONGEST_GAP = SDL_NS_PER_SECOND / 2;
    uint64_t next = SDL_GetTicksNS(), now;

    (void)unused;
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_TIME_CRITICAL);
    while (!SDL_GetAtomicInt(&closing)) {
        SDL_LockMutex(midi_lock);
        midi_tick(send_message, is_roland, sound_driver_tick);
        if (volume_waits)
            volume_waits--;
        else if (SDL_GetAtomicInt(&volume) != volume_sent)
            send_volume(SDL_GetAtomicInt(&volume));
        SDL_UnlockMutex(midi_lock);
        next += TICK;
        now = SDL_GetTicksNS();
        if (next > now)
            SDL_DelayNS(next - now);
        else if (now - next > LONGEST_GAP)      /* the PC was asleep */
            next = now;
    }
    return 0;
}

/* A Roland, or a program that imitates one, is there if the name of an output says so. */
static bool find_roland(UINT *number)
{
    static const char *const names[] = { "MT-32", "MT32", "LAPC", "CM-32L", "CM-64" };
    MIDIOUTCAPSA about;

    for (*number = 0; *number < midiOutGetNumDevs(); ++*number)
        if (midiOutGetDevCapsA(*number, &about, sizeof about) == MMSYSERR_NOERROR)
            for (size_t i = 0; i < SDL_arraysize(names); i++)
                if (SDL_strcasestr(about.szPname, names[i]))
                    return true;
    return false;
}

static bool open_output(UINT number)
{
    return midiOutOpen(&output, number, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR;
}

/* Without a Roland, the music goes to the output that is chosen in Windows, or to the first one. */
bool midi_open(void)
{
    UINT number;

    is_roland = find_roland(&number) && open_output(number);
    if (!is_roland && !open_output(MIDI_MAPPER) && !open_output(0))
        return false;
    midi_volume(settings.volume);
    midi_lock = SDL_CreateMutex();
    thread = SDL_CreateThread(keep_time, "music", NULL);
    return thread != NULL;
}

/* The Roland does not know that the game is over, so its notes would never end. */
void midi_close(void)
{
    if (!thread)
        return;
    SDL_SetAtomicInt(&closing, 1);
    SDL_WaitThread(thread, NULL);
    midiOutReset(output);
    midiOutClose(output);
}
