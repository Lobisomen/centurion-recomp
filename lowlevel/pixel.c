#include "pixels.h"

/* 0:830a */
void draw_pixel(int16_t x, int16_t y)
{
    uint8_t *row, color = (uint8_t)draw_color;

    if (y < draw_target.clip.top || y > draw_target.clip.bottom || x < draw_target.clip.left || x > draw_target.clip.right)
        return;
    row = row_start(&draw_target, y);
    switch (graphics_display) {
    case DISPLAY_VGA:
        row[x] = color_inverts() ? row[x] ^ color : color;
        break;
    case DISPLAY_EGA:
        ega_put(row + (x >> 3), 0x80 >> (x & 7), color, color_inverts());
        break;
    case DISPLAY_TANDY:
        tandy_put(row + (x >> 1), half_mask(x), color, color_inverts());
        break;
    }
}

/* 0:83e9 - The original does not check whether the place is on the screen. */
uint16_t pixel_color(int16_t x, int16_t y)
{
    const uint8_t *row;
    uint16_t color = 0;

    if (y < 0 || y >= SCREEN_HEIGHT || x < 0 || x >= SCREEN_WIDTH)
        return 0;
    row = row_start(&draw_target, y);
    switch (graphics_display) {
    case DISPLAY_VGA:
        return row[x];
    case DISPLAY_EGA:
        for (int plane = 0; plane < EGA_PLANES; plane++)
            color |= (ega_read(row + (x >> 3), plane) >> (7 - (x & 7)) & 1) << plane;
        return color;
    case DISPLAY_TANDY:
        return x & 1 ? row[x >> 1] & 15 : row[x >> 1] >> 4;
    }
    return 0;
}

/* 0:8466, 0:8488 - Show the game's own mode on the screen, and work out where each row begins. A Tandy has the first
 * of every four rows in the first part of its memory, the second ones in the next part, and so on. */
void show_visible_screen(void)
{
    enum { TANDY_PART = 0x2000 };

    for (int y = 0; y < SCREEN_HEIGHT; y++)
        switch (graphics_display) {
        case DISPLAY_VGA:
            screen_rows[y] = y * SCREEN_WIDTH;
            break;
        case DISPLAY_EGA:
            screen_rows[y] = y * (SCREEN_WIDTH / 8);
            break;
        case DISPLAY_TANDY:
            screen_rows[y] = y % 4 * TANDY_PART + y / 4 * (SCREEN_WIDTH / 2);
            break;
        }
    visible_screen.pixels = graphics_mode_show();
}
