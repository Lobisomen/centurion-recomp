/* Helpers for the drawing functions: how the displays keep their pixels. See machine.h. */
#ifndef PIXELS_H
#define PIXELS_H

#include "../game/game.h"

enum { DISPLAY_VGA = 2, DISPLAY_EGA = 4, DISPLAY_TANDY = 6 };      /* graphics_display */
enum { SCREEN_WIDTH = 320, SCREEN_HEIGHT = 200, EGA_PLANES = 4 };
enum { SCREEN_BYTES = SCREEN_WIDTH * SCREEN_HEIGHT };              /* for VGA */

/* Whether draw_color is combined with what is there */
static inline bool color_inverts(void)
{
    return draw_color >> 8 == 0x40;
}

/* Change the pixels of one byte that have a bit in `mask` */
static inline void ega_put(uint8_t *place, uint8_t mask, uint8_t color, bool invert)
{
    for (int plane = 0; plane < EGA_PLANES; plane++) {
        uint8_t old = ega_read(place, plane), bits = color >> plane & 1 ? 0xFF : 0;

        if (invert)
            bits ^= old;
        ega_write(place, plane, (uint8_t)((old & ~mask) | (bits & mask)));
    }
}

static inline void ega_copy(const uint8_t *from, uint8_t *to, int bytes)
{
    for (int i = 0; i < bytes; i++)
        for (int plane = 0; plane < EGA_PLANES; plane++)
            ega_write(to + i, plane, ega_read(from + i, plane));
}

static inline void tandy_put(uint8_t *place, uint8_t mask, uint8_t color, bool invert)
{
    uint8_t both = (uint8_t)((color & 15) * 0x11);

    *place = invert ? *place ^ (both & mask) : (uint8_t)((*place & ~mask) | (both & mask));
}

/* The upper half is the pixel on the left. */
static inline uint8_t half_mask(int x)
{
    return x & 1 ? 0x0F : 0xF0;
}

static inline uint8_t *row_start(const DrawTarget *target, int y)
{
    return target->pixels + target->row_offsets[y];
}

#endif
