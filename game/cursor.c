/* In the port, the player can have a cursor that moves smoothly. The window draws it over the picture then, and here it is
 * only noted where it is. */
#include "game.h"

static bool over_picture;               /* the visible cursor is such a one, so there is none in the picture */

bool cursor_is_over_picture(void)
{
    return cursor_visible && over_picture;
}

static void draw(int16_t x, int16_t y)
{
    Point place = { x - cursor_shape->hotspot_x, y - cursor_shape->hotspot_y };

    over_picture = cursor_is_smooth(x, y);
    if (!over_picture) {
        surface_grab(&draw_target, &place, &cursor_background);
        sprite_draw(cursor_shape, x, y);
    }
}

static void remove_from_picture(void)
{
    Point place = { cursor_position.x - cursor_shape->hotspot_x, cursor_position.y - cursor_shape->hotspot_y };

    if (!over_picture)
        surface_draw(&draw_target, &place, &cursor_background);
}

/* 0:1be4 - Let a visible pointer follow the mouse. */
void cursor_move(int16_t x, int16_t y)
{
    if (cursor_visible && (cursor_visible == 0 || cursor_position.x != x || cursor_position.y != y)) {
        if (!over_picture)
            retrace_wait();
        if (cursor_visible)
            remove_from_picture();
        draw(x, y);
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
    if (cursor_visible == 0) {
        draw(cursor_position.x, cursor_position.y);
        cursor_visible = -1;
    }
}

/* 0:1d17 */
void cursor_hide(void)
{
    if (cursor_visible) {
        remove_from_picture();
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
    if (cursor_stack_count) {
        cursor_stack_count--;
        if (cursor_visible)
            cursor_hide();
        cursor_visible = (int8_t)cursor_stack[cursor_stack_count];
        if (cursor_visible) {
            draw(cursor_position.x, cursor_position.y);
            cursor_visible = -1;
        }
    }
}

/* 0:1df3 - Takes effect the next time the pointer is drawn. */
void cursor_set_shape(Sprite *shape)
{
    cursor_shape = shape;
}
