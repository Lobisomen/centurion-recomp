/* Time. The game sets the timer of the PC so that it ticks after every 0x3FFF of its 1,193,182 counts in a second,
 * which makes 72.8 ticks a second. A VGA monitor shows 70 pictures in that time. If the player wants the game to be faster
 * or slower, only these ticks are; the music has a clock of its own. */
#include "pc.h"
#include "../game/game.h"

static const uint64_t PICTURE = SDL_NS_PER_SECOND / 70;     /* nanoseconds */

static bool ticking;
static uint64_t next_tick, next_look, next_picture, next_cursor;

static uint64_t tick_time(void)
{
    return TIMER_TICK * SDL_NS_PER_SECOND / TIMER_CLOCK * GAME_SPEED_NORMAL / (uint64_t)settings.game_speed;
}

void timer_install(void)
{
    ticking = true;
    next_tick = SDL_GetTicksNS() + tick_time();
}

void timer_restore(void)
{
    ticking = false;
}

float tick_part(void)
{
    const uint64_t tick = tick_time(), now = SDL_GetTicksNS();

    if (now >= next_tick)
        return 1;
    return 1 - (float)SDL_min(next_tick - now, tick) / (float)tick;
}

/* If nothing ran for a while, because somebody held the window with the mouse or the PC was asleep, the game does not
 * notice. */
static uint32_t ticks_since_last_time(uint64_t now)
{
    static const uint64_t LONGEST_GAP = SDL_NS_PER_SECOND / 2;
    const uint64_t tick = tick_time();
    uint32_t ticks;

    if (now < next_tick)
        return 0;
    ticks = (uint32_t)SDL_min((now - next_tick) / tick + 1, UINT32_MAX);
    next_tick += ticks * tick;
    return ticks * tick > LONGEST_GAP ? 1 : ticks;
}

/* All that a waiting game can notice is a tick or something that the player does. If it asks very often without either,
 * the program sleeps until there is one, or until the smooth cursor can move again. */
void let_time_pass(void)
{
    enum { ENOUGH = 200 };
    static int asked;
    uint64_t now = SDL_GetTicksNS();
    uint32_t ticks = ticking ? ticks_since_last_time(now) : 0;

    if (ticks) {
        timer_interrupt(ticks);
        display_tick(ticks);
        asked = 0;
    } else if (ticking && ++asked > ENOUGH) {
        uint64_t until = next_cursor > now ? SDL_min(next_tick, next_cursor) : next_tick;

        SDL_WaitEventTimeout(NULL, (int32_t)((until - now) / SDL_NS_PER_MS) + 1);
        next_look = 0;
    }
    if (now >= next_look) {
        next_look = now + SDL_NS_PER_MS;
        window_handle_events();
    }
    if (now >= next_picture) {
        next_picture = now + PICTURE;
        window_show_picture(false);
    } else if (now >= next_cursor && window_show_cursor())
        next_cursor = now + window_cursor_time();
}

/* The game draws over the picture right after this, so what it has drawn until now is shown first. */
void retrace_wait(void)
{
    uint64_t now = SDL_GetTicksNS();

    window_show_picture(false);
    SDL_DelayNS(PICTURE - now % PICTURE);
    let_time_pass();
}

/* The BIOS counted 0x10000 ticks in an hour. */
void bios_clock(uint16_t ticks[2])
{
    SDL_Time time = 0;
    SDL_DateTime now = { 0 };
    uint32_t count;

    SDL_GetCurrentTime(&time);
    SDL_TimeToDateTime(time, &now, true);
    count = (uint32_t)(((now.hour * 60 + now.minute) * 60 + now.second + now.nanosecond / 1e9) * 0x10000 / 3600);
    ticks[0] = (uint16_t)(count >> 16);
    ticks[1] = (uint16_t)count;
}
