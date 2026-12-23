#include "pixels.h"

/* The original draws lines outside of the screen as well, over whatever is in memory there. */
static void put(int x, int y)
{
    uint8_t *row, color = (uint8_t)draw_color;

    if (y < 0 || y >= SCREEN_HEIGHT || x < 0 || x >= SCREEN_WIDTH)
        return;
    row = row_start(&draw_target, y);
    switch (graphics_display) {
    case DISPLAY_VGA:
        row[x] = color;
        break;
    case DISPLAY_EGA:
        ega_put(row + (x >> 3), 0x80 >> (x & 7), color, false);
        break;
    case DISPLAY_TANDY:
        tandy_put(row + (x >> 1), half_mask(x), color, false);
        break;
    }
}

/* 0:9288 - A line from one point to the other (Bresenham's method). It always goes from left to right, does not stay
 * inside of the clip area and never combines colors. */
void draw_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int x, y, across, down, step, error;

    if (x1 > x2) {
        int16_t other = x1;

        x1 = x2;
        x2 = other;
        other = y1;
        y1 = y2;
        y2 = other;
    }
    x = x1;
    y = y1;
    across = x2 - x1;
    down = abs(y2 - y1);
    step = y2 < y1 ? -1 : 1;
    if (across > down) {
        error = 2 * down - across;
        for (int left = across; left >= 0; left--) {
            put(x++, y);
            if (error >= 0) {
                y += step;
                error -= 2 * across;
            }
            error += 2 * down;
        }
    } else {
        error = 2 * across - down;
        for (int left = down; left >= 0; left--) {
            put(x, y);
            y += step;
            if (error >= 0) {
                x++;
                error -= 2 * down;
            }
            error += 2 * across;
        }
    }
}
