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

static void send_message(const uint8_t *bytes, int size)
{
    enum { SYSTEM_MESSAGE = 0xF0 };

    if (bytes[0] == SYSTEM_MESSAGE)
        send_system_message(bytes, size);
    else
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
