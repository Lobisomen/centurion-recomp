#include "pixels.h"

/* Rows from `first` to `last`, both already inside of the screen */
static void fill(int left, int right, int first, int last)
{
    uint8_t color = (uint8_t)draw_color;
    bool invert = color_inverts();

    for (int y = first; y <= last; y++) {
        uint8_t *row = row_start(&draw_target, y);

        switch (graphics_display) {
        case DISPLAY_VGA:
            if (invert)
                for (int x = left; x <= right; x++)
                    row[x] ^= color;
            else
                memset(row + left, color, (size_t)(right - left + 1));
            break;
        case DISPLAY_EGA:
            for (int byte = left >> 3; byte <= right >> 3; byte++) {
                uint8_t mask = 0xFF;

                if (byte == left >> 3)
                    mask &= left_masks[left & 7];
                if (byte == right >> 3)
                    mask &= right_masks[right & 7];
                ega_put(row + byte, mask, color, invert);
            }
            break;
        case DISPLAY_TANDY:
            for (int x = left; x <= right; x++)
                tandy_put(row + (x >> 1), half_mask(x), color, invert);
            break;
        }
    }
}

/* 0:7ea0 - Fill a rectangle between two opposite corners, both included. */
void draw_filled(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int left = max(min(x1, x2), draw_target.clip.left), right = min(max(x1, x2), draw_target.clip.right);
    int first = max(min(y1, y2), draw_target.clip.top), last = min(max(y1, y2), draw_target.clip.bottom);

    if (left <= right)
        fill(left, right, first, last);
}

/* 0:7ef6 */
void draw_horizontal(int16_t x1, int16_t y, int16_t x2)
{
    draw_filled(x1, y, x2, y);
}
