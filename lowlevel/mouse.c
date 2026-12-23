/* The mouse. If there is none, the arrow keys move the pointer; see key_poll_as_mouse. */
#include "../game/game.h"

/* 0:0632 - Returns whether there is a mouse. */
int16_t mouse_reset(void)
{
    return mouse_driver_reset() ? TRUE : FALSE;
}

/* 0:0644 */
void mouse_poll(void)
{
    mouse_button = mouse_present;
    if (mouse_present)
        mouse_button = mouse_driver_read(&mouse_position);
    else
        let_time_pass();
}

/* 0:066a */
void mouse_move_to(uint16_t x, int16_t y)
{
    mouse_position = (Point){ x, y };
    if (mouse_present)
        mouse_driver_move(x, y);
    mouse_poll();
}

/* 0:0692 - Count how often a button (0 = left, 1 = right) was pressed since the last call. The position becomes the one
 * where that happened last. */
void mouse_poll_presses(uint16_t button)
{
    if (mouse_present)
        mouse_button = mouse_driver_presses(button, &mouse_click_count, &mouse_position);
}

/* 0:06b3 - The same for letting go of the button. The game never uses it. */
void mouse_poll_releases(uint16_t button)
{
    if (mouse_present)
        mouse_button = mouse_driver_releases(button, &mouse_click_count, &mouse_position);
}

/* 0:06e4 - Keep the mouse between two columns of the screen. */
void mouse_limit_x(int16_t left, int16_t right)
{
    mouse_limits.left = left;
    mouse_limits.right = right;
    if (mouse_present)
        mouse_driver_columns(left, right);
}

/* 0:0709 - The same for rows. */
void mouse_limit_y(int16_t top, int16_t bottom)
{
    mouse_limits.top = top;
    mouse_limits.bottom = bottom;
    if (mouse_present)
        mouse_driver_rows(top, bottom);
}
