#include "game.h"

/* 0:22ca - Get the memory that flood_fill needs. Returns false if there is none. */
int16_t flood_memory_reserve(void)
{
    fill_places = heap_reserve_cleared(500, 4);
    if (fill_places)
        return -1;
    return 0;
}

/* 0:22e0 - Give it back. */
void flood_memory_free(void)
{
    heap_free(fill_places);
}

/* 0:22e8 - Give a new color to everything that is connected to a point and has the same color. This
 * colors the borders of the provinces on the map. Original quirk: the borders of four provinces
 * reach the left or upper edge, and there it looks at other memory. The row above the screen begins
 * where shark_y[1] of the last sea battle says. Nobody can see it, because whatever it finds there,
 * nothing is drawn beyond the edge. The area is filled in rows. Where a new part of the row above
 * or below begins, its first point waits in a ring of 500. */
void flood_fill(int16_t x, int16_t y, uint16_t color)
{
    int16_t above, below;
    uint16_t old, first, last;

    draw_color = color;
    old = pixel_color(x, y);
    if (old != color) {
        first = 0;
        last = 1;
        fill_places[0].x = x;
        fill_places[0].y = y;
        while (first != last) {
            x = fill_places[first].x;
            y = fill_places[first].y;
            first = (uint16_t)(first + 1) % 500;
            if (x < 319 && y < 199) {
                while (pixel_color(x, y) == old) {
                    if (x >= 319)
                        break;
                    x--;
                }
                above = below = -1;
                while (pixel_color(++x, y) == old && x < 319) {
                    draw_pixel(x, y);
                    if (pixel_color(x, y - 1) == old && above) {
                        above = 0;
                        fill_places[last % 500].x = x;
                        fill_places[last % 500].y = y - 1;
                        last = (uint16_t)(last + 1) % 500;
                    } else
                        above = -1;
                    if (pixel_color(x, y + 1) == old && below) {
                        below = 0;
                        fill_places[last % 500].x = x;
                        fill_places[last % 500].y = y + 1;
                        last = (uint16_t)(last + 1) % 500;
                    } else
                        below = -1;
                }
            }
        }
    }
}

/* 0:30e4 - Draw the large panel with a decorated frame, used for menus with pictures. */
void draw_panel(int16_t x, int16_t y)
{
    int16_t part;

    draw_color = menu_color;
    draw_filled(x + 4, y + 3, x + 146, y + 113);
    for (part = 0; part < 4; part++)
        sprite_draw(panel_frame + part, x, y);
}

/* 0:3132 - The same with a second, thinner border inside. */
void draw_box(int16_t left, int16_t top, int16_t right, int16_t bottom, uint16_t color)
{
    if (color != BOX_NOT_FILLED) {
        draw_color = color;
        draw_filled(left, top, right, bottom);
    }
    draw_color = COLOR_GRAY;
    draw_line(left, top, left, bottom);
    draw_line(left + 1, top + 1, left + 1, bottom - 1);
    draw_line(right, top, right, bottom);
    draw_line(right - 1, top + 1, right - 1, bottom - 1);
    draw_line(left + 3, top + 3, left + 3, bottom - 3);
    draw_horizontal(left + 3, bottom - 3, right - 3);
    draw_line(right - 3, bottom - 3, right - 3, top + 3);
    draw_horizontal(left + 3, top + 3, right - 3);
    draw_color = COLOR_BLACK;
    draw_horizontal(left, bottom, right);
    draw_horizontal(left + 1, bottom - 1, right - 1);
    draw_color = COLOR_WHITE;
    draw_horizontal(left, top, right);
    draw_horizontal(left + 1, top + 1, right - 1);
}

/* 0:3231 - Draw a box with a border of two pixels that looks raised. The color is for the inside;
 * draw_color is white afterwards. */
void draw_frame(int16_t left, int16_t top, int16_t right, int16_t bottom, uint16_t color)
{
    if (color != BOX_NOT_FILLED) {
        draw_color = color;
        draw_filled(left, top, right, bottom);
    }
    draw_color = COLOR_GRAY;
    draw_line(left, top, left, bottom);
    draw_line(left + 1, top + 1, left + 1, bottom - 1);
    draw_line(right, top, right, bottom);
    draw_line(right - 1, top + 1, right - 1, bottom - 1);
    draw_color = COLOR_BLACK;
    draw_horizontal(left, bottom, right);
    draw_horizontal(left + 1, bottom - 1, right - 1);
    draw_color = COLOR_WHITE;
    draw_horizontal(left, top, right);
    draw_horizontal(left + 1, top + 1, right - 1);
}

/* 0:32e0 - Draw the shadow of a rectangle, below it and to the right. */
void draw_shadow(int16_t left, int16_t top, int16_t right, int16_t bottom)
{
    draw_color = COLOR_BLACK;
    draw_horizontal(left + 1, bottom + 1, right + 1);
    draw_line(right + 1, top + 1, right + 1, bottom + 1);
    draw_color = COLOR_GRAY;
    draw_horizontal(left + 2, bottom + 2, right + 2);
    draw_line(right + 2, top + 2, right + 2, bottom + 2);
}
