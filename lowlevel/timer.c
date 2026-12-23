/* Sixteen stopwatches, 0 to 15, and the interrupt that counts timer_ticks, 72.8 of them in a second. Here it comes from
 * let_time_pass, so every function that waits calls that. */
#include "../game/game.h"

/* 0:0000 - Some ticks have passed. Ctrl+S has changed sound_on, and the sound driver hears of it here. The original also
 * lets the driver play on, and the BIOS keep the time of day; both happen elsewhere now. */
void timer_interrupt(uint32_t ticks)
{
    timer_ticks += ticks;
    if (sound_present && sound_on != driver_sound_on) {
        driver_sound_on = sound_on;
        sound_driver_switch(sound_on != 0);
    }
}

/* 0:00d7 */
void timer_start(uint16_t timer)
{
    timer_started_at[timer & 0xF] = timer_ticks;
}

/* 0:00f8 */
void timer0_start(void)
{
    timer_start(0);
}

/* 0:00ff */
void timer_start_all(void)
{
    uint16_t timer = 16;

    while (timer--)
        timer_start(timer);
}

/* 0:011f - Wait until this many ticks have passed since timer 0 was started. */
void timer0_wait(uint16_t ticks)
{
    const uint32_t wanted = timer_started_at[0] + ticks;

    while (wanted > timer_ticks)
        let_time_pass();
}

/* 0:0143 - Let some time pass, but stop at a click or a key. The original goes wrong if there is no mouse and the arrow
 * keys move the pointer meanwhile: if the pointer is visible, the end of the wait becomes some unrelated number, and if
 * it is hidden, the wait ends as soon as it gets beyond column 255. That is not so here. */
void pause_wait(uint16_t ticks)
{
    uint32_t wanted;

    timer0_start();
    wanted = timer_started_at[0] + ticks;
    do {
        mouse_poll();                   /* here, the time passes in this */
        if (mouse_button != 0)
            return;
        if (key_poll_as_mouse() != 0)
            return;
    } while (wanted > timer_ticks);
}

/* 0:0183 - Ticks since the timer was started, or 65535 for "a long time". Original quirk: it is also 65535 whenever the
 * upper half of the tick counter has changed since the start, even if only a few ticks have passed. That happens once
 * every 65536 ticks, about every 15 minutes. */
uint16_t timer_elapsed(uint16_t timer)
{
    uint32_t started = timer_started_at[timer & 0xF];

    let_time_pass();                    /* many loops only ask this, over and over */
    return started >> 16 == timer_ticks >> 16 ? (uint16_t)(timer_ticks - started) : 0xFFFF;
}

/* 0:01ae */
uint16_t timer0_elapsed(void)
{
    return timer_elapsed(0);
}
