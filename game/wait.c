#include "game.h"

/* 0:3599 - Wait for a click or a key. Returns MOUSE_LEFT, MOUSE_RIGHT, or 0 for a key, which is in
 * `last_key` then. */
uint8_t click_wait(void)
{
    uint8_t key;

    mouse_poll();
    while (mouse_button == 0) {
        mouse_poll();
        cursor_move(mouse_position.x, mouse_position.y);
        help_follow();
        key = key_poll_as_mouse();
        if (key) {
            last_key = key;
            return 0;
        }
    }
    last_key = 0;
    if (mouse_button & 1)
        return 1;
    if (mouse_button & 2)
        return 2;
    return 0;
}

/* 0:35d9 - Wait until no button is down. */
void click_end(void)
{
    while (mouse_button) {
        mouse_poll();
        cursor_move(mouse_position.x, mouse_position.y);
    }
}

/* 0:35f7 - Wait until the player has seen something. A button that is still down does not count. */
void confirm_wait(void)
{
    click_end();
    click_wait();
    click_end();
}

/* 0:3601 - Character of the next key that was pressed, or 0. If there is no mouse, some keys stand
 * in for it: Insert and the space bar for the left button, Enter and + for the right one. The arrow
 * keys move the pointer, in small steps together with Ctrl. */
uint8_t key_poll_as_mouse(void)
{
    uint8_t key;
    int16_t step_x, step_y;

    step_y = step_x = 8;
    key = key_poll();
    if (!mouse_present) {
        switch (key) {
        case 13:
        case '+':
            mouse_button = 2;
            key = 0;
            break;
        case 16:
        case ' ':
            mouse_button = 1;
            key = 0;
            break;
        }
        if (arrows_held && timer0_elapsed() >= player_ticks(2)) {
            timer0_start();
            if (shift_keys & 0x14)
                step_x = step_y = 1;
            if (arrows_held & 8)
                step_y = -step_y;
            if (arrows_held & 2)
                step_x = -step_x;
            if (arrows_held & 12) {
                mouse_position.y += step_y;
                mouse_position.y = mouse_position.y > mouse_limits.bottom ? mouse_limits.bottom : mouse_position.y;
                mouse_position.y = mouse_position.y < mouse_limits.top ? mouse_limits.top : mouse_position.y;
            }
            if (arrows_held & 3) {
                mouse_position.x += step_x;
                mouse_position.x = mouse_position.x > mouse_limits.right ? mouse_limits.right : mouse_position.x;
                mouse_position.x = mouse_position.x < mouse_limits.left ? mouse_limits.left : mouse_position.x;
            }
            cursor_move(mouse_position.x, mouse_position.y);
            if (arrow_repeats == 0)
                arrows_held ^= arrow_last;
        }
    }
    return key;
}
