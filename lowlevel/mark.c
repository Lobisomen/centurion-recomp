#include "pixels.h"

/* 4:de94 - Draw a mark on the track: a column of 16 dots, one for each bit of `looks` that is set. Only the upper and
 * lower edge are checked, and there must be more than one row left above the lower one. EGA and Tandy cards draw
 * whole bytes, so there the place is not exact. */
void track_mark_draw(int16_t x, int16_t y, uint16_t looks)
{
    enum { ROWS = 16, LEFT_COLOR = 0x52, RIGHT_COLOR = 0x56 };
    int hidden = draw_target.clip.top - y, left = draw_target.clip.bottom - y;

    if (hidden >= ROWS || left <= 0 || x < 0 || x >= SCREEN_WIDTH - 1)
        return;
    if (hidden >= 0) {
        looks <<= hidden;
        y += hidden;
    }
    if (left < ROWS)
        looks &= mark_lowest_rows[left];
    for (; looks; looks <<= 1, y++) {
        uint8_t *row = row_start(&draw_target, y);

        if (!(looks & 0x8000))
            continue;
        switch (graphics_display) {
        case DISPLAY_VGA:
            row[x] = LEFT_COLOR;
            row[x + 1] = RIGHT_COLOR;
            break;
        case DISPLAY_EGA:
            ega_put(row + (x >> 3), 0x20, COLOR_WHITE, false);
            ega_put(row + (x >> 3), 0x10, COLOR_GRAY, false);
            break;
        case DISPLAY_TANDY:
            row[x >> 1] = 0xF8;
            break;
        }
    }
}
