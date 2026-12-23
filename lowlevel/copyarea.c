#include "pixels.h"

/* 0:0494 - Copy a full VGA screen. The original took two memory segments. */
void screen_copy(const uint8_t *from, uint8_t *to)
{
    memmove(to, from, SCREEN_BYTES);
}

/* 0:953a - EGA and Tandy cards copy whole bytes. */
void screen_copy_area(const DrawTarget *from, const DrawTarget *to, const Rect *area, int16_t x, int16_t y)
{
    int shift = graphics_display == DISPLAY_EGA ? 3 : graphics_display == DISPLAY_TANDY ? 1 : 0;
    int first = area->left >> shift, bytes = (area->right >> shift) - first + 1;

    for (int row = 0; row <= area->bottom - area->top; row++) {
        const uint8_t *source = row_start(from, area->top + row) + first;
        uint8_t *place = row_start(to, y + row) + (x >> shift);

        if (graphics_display == DISPLAY_EGA)
            ega_copy(source, place, bytes);
        else if (bytes > 0)
            memmove(place, source, bytes);
    }
}

/* 0:965e - Copy an area from one page of a Tandy to the same place on the other. Every row waits in normal memory while
 * the page changes. In the end, the visible page is the one to draw on. */
void copy_tandy_page(uint8_t from, uint8_t to, const Rect *area)
{
    enum { SHOW_PAGE_6 = 0xC6, DRAW_ON = 8 };       /* for the page register, see machine.h */
    uint8_t row[SCREEN_WIDTH / 2], *place;
    int left = area->left >> 1, bytes = (area->right >> 1) - left + 1, y = area->top;

    if (graphics_display != DISPLAY_TANDY)
        return;
    do {
        place = row_start(&visible_screen, y) + left;
        tandy_page_register(SHOW_PAGE_6 | from * DRAW_ON);
        memcpy(row, place, bytes);
        tandy_page_register(SHOW_PAGE_6 | to * DRAW_ON);
        memcpy(place, row, bytes);
    } while (++y <= area->bottom);
    tandy_page_register(SHOW_PAGE_6 | 6 * DRAW_ON);
}
