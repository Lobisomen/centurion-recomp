#include "game.h"

/* 0:1be4 - Let a visible pointer follow the mouse. */
void cursor_move(int16_t x, int16_t y)
{
    Point old, place;

    if (cursor_visible && (cursor_visible == 0 || cursor_position.x != x || cursor_position.y != y)) {
        old.x = cursor_position.x - cursor_shape->hotspot_x;
        old.y = cursor_position.y - cursor_shape->hotspot_y;
        place.x = x - cursor_shape->hotspot_x;
        place.y = y - cursor_shape->hotspot_y;
        retrace_wait();
        if (cursor_visible)
            surface_draw(&draw_target, &old, &cursor_background);
        surface_grab(&draw_target, &place, &cursor_background);
        sprite_draw(cursor_shape, x, y);
        cursor_visible = -1;
        cursor_position.x = x;
        cursor_position.y = y;
    }
}

/* 0:1c7d - Reserve memory for what is below the pointer. False if there is not enough. */
int16_t cursor_reserve_background(void)
{
    cursor_background.height = 16;
    if (graphics_display == 4) {
        cursor_background.pixels = visible_screen.pixels + 8000;
        cursor_background.row_bytes = 3;
    } else {
        cursor_background.row_bytes = graphics_display == 6 ? 12 : 24;
        cursor_background.pixels = large_block_reserve(cursor_background.row_bytes);
        if (cursor_background.pixels == 0)
            return 0;
    }
    return -1;
}

/* 0:1ccc */
void cursor_show(void)
{
    Point place;

    if (cursor_visible == 0) {
        place.x = cursor_position.x - cursor_shape->hotspot_x;
        place.y = cursor_position.y - cursor_shape->hotspot_y;
        surface_grab(&draw_target, &place, &cursor_background);
        sprite_draw(cursor_shape, cursor_position.x, cursor_position.y);
        cursor_visible = -1;
    }
}

/* 0:1d17 */
void cursor_hide(void)
{
    Point place;

    if (cursor_visible) {
        place.x = cursor_position.x - cursor_shape->hotspot_x;
        place.y = cursor_position.y - cursor_shape->hotspot_y;
        surface_draw(&draw_target, &place, &cursor_background);
        cursor_visible = 0;
    }
}

/* 0:1d53 - Remember whether the pointer is visible, then show or hide it. Every call needs a
 * cursor_pop, which goes back to the earlier state. If the list of states is full, nothing happens
 * at all. */
void cursor_push(int16_t change)
{
    if (cursor_stack_count < 30) {
        cursor_stack[cursor_stack_count] = cursor_visible;
        cursor_stack_count++;
        if (change == 1)
            cursor_show();
        else if (change == 0)
            cursor_hide();
    }
}

/* 0:1d88 - Go back to the state before the last cursor_push. A visible pointer is drawn again,
 * because it may have moved or something may have changed below it. */
void cursor_pop(void)
{
    Point place;

    if (cursor_stack_count) {
        cursor_stack_count--;
        if (cursor_visible)
            cursor_hide();
        cursor_visible = (int8_t)cursor_stack[cursor_stack_count];
        if (cursor_visible) {
            place.x = cursor_position.x - cursor_shape->hotspot_x;
            place.y = cursor_position.y - cursor_shape->hotspot_y;
            surface_grab(&draw_target, &place, &cursor_background);
            sprite_draw(cursor_shape, cursor_position.x, cursor_position.y);
            cursor_visible = -1;
        }
    }
}

/* 0:1df3 - Takes effect the next time the pointer is drawn. */
void cursor_set_shape(Sprite *shape)
{
    cursor_shape = shape;
}
