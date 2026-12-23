#include "pixels.h"

/* A pixel of a sprite for VGA or Tandy: two are in each byte. */
static int packed_pixel(const uint8_t *row, int x)
{
    return x & 1 ? row[x >> 1] & 15 : row[x >> 1] >> 4;
}

/* One row for an EGA card. A sprite has five planes there; the last one has ones where it is not transparent. `shift`
 * is where the sprite begins on the screen. */
static void draw_ega_row(uint8_t *to, const uint8_t *from, int plane_size, int left, int right, int shift)
{
    for (int byte = left >> 3; byte <= right >> 3; byte++) {
        uint8_t planes[EGA_PLANES + 1] = { 0 };

        for (int x = max(byte * 8, left); x <= min(byte * 8 + 7, right); x++)
            for (int plane = 0; plane <= EGA_PLANES; plane++) {
                int at = x - shift;

                if (from[plane * plane_size + (at >> 3)] & 0x80 >> (at & 7))
                    planes[plane] |= 0x80 >> (x & 7);
            }
        for (int plane = 0; plane < EGA_PLANES; plane++) {
            uint8_t mask = planes[EGA_PLANES], old = ega_read(to + byte, plane);

            ega_write(to + byte, plane, (old & ~mask) | (planes[plane] & mask));
        }
    }
}

/* 0:8e8e - Draw a sprite with its hotspot at (x, y). NULL draws nothing. */
void sprite_draw(const Sprite *sprite, int16_t x, int16_t y)
{
    Rect whole, seen;

    if (sprite == NULL || sprite->pixels == NULL)
        return;
    whole.left = x - sprite->hotspot_x;
    whole.right = whole.left + sprite->width - 1;
    whole.top = y - sprite->hotspot_y;
    whole.bottom = whole.top + sprite->height - 1;
    if (!rect_intersect(&whole, (Rect *)&draw_target.left, &seen))
        return;
    for (int row = seen.top; row <= seen.bottom; row++) {
        const uint8_t *from = sprite->pixels + (row - whole.top) * sprite->row_bytes;
        uint8_t *to = row_start(&draw_target, row);

        if (graphics_display == DISPLAY_EGA) {
            draw_ega_row(to, from, sprite->height * sprite->row_bytes, seen.left, seen.right, whole.left);
            continue;
        }
        for (int column = seen.left; column <= seen.right; column++) {
            int color = packed_pixel(from, column - whole.left);

            if (color == sprite->transparent)
                continue;
            if (graphics_display == DISPLAY_VGA)
                to[column] = picture_palettes[sprite->palette][color];
            else
                tandy_put(to + (column >> 1), half_mask(column), color, false);
        }
    }
}
