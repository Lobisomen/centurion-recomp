#include "game.h"

/* 0:67da - Put the last picture of a moving scene on both screens. EGA and Tandy cards may be
 * showing the hidden screen, see screen_page; then it is copied to the visible one. */
void screen_save_scene(void)
{
    if (screen_page != 1 && graphics_display != 2)
        screen_show_area(0, 0, 319, 199);
    else
        screen_save_area(0, 0, 319, 199);
}

/* 0:6808 - On a Tandy, draw_target stays as it is, with its clip area. */
void draw_to_hidden_screen(void)
{
    if (graphics_display != 6)
        draw_target = hidden_screen;
    else
        tandy_page_register(0xe6);
}

/* 0:6833 */
void draw_to_visible_screen(void)
{
    draw_target = visible_screen;
    if (graphics_display == 6)
        tandy_page_register(0xf6);
}

/* 0:685b - Go back to drawing on the visible screen. Returns the page that was shown before. */
uint8_t screen_flip_end(void)
{
    uint8_t flipped;

    flipped = screen_page != 0;
    if (screen_page == 0)
        screen_flip();
    if (graphics_display == 6)
        tandy_page_register(0xf6);
    screen_page = 0;
    draw_target = visible_screen;
    return flipped;
}

/* 0:68ab - Show what was drawn, and draw the next picture on the other screen. Returns the page. */
uint8_t screen_flip(void)
{
    screen_page ^= 1;
    switch (graphics_display) {
    case 2:
        draw_target = hidden_screen;
        screen_copy(hidden_screen.pixels, visible_screen.pixels);
        break;
    case 4:
        retrace_wait();
        if (screen_page) {
            ega_screen_show(visible_screen.pixels);
            draw_target = hidden_screen;
        } else {
            ega_screen_show(hidden_screen.pixels);
            draw_target = visible_screen;
        }
        retrace_wait();
        break;
    case 6:
        if (screen_page)
            tandy_page_register(0xe6);
        else
            tandy_page_register(0xf4);
        break;
    }
    if (screen_page)
        return 1;
    return 0;
}

/* 0:693f - Keep a copy of what is visible, for example before a window covers it. The mouse pointer
 * is not copied. */
void screen_save_area(int16_t left, int16_t top, int16_t right, int16_t bottom)
{
    Rect area;

    area.left = left;
    area.top = top;
    area.right = right;
    area.bottom = bottom;
    cursor_push(0);
    if (graphics_display == 6)
        copy_tandy_page(6, 4, &area);
    else
        screen_copy_area(&visible_screen, &hidden_screen, &area, area.left, area.top);
    cursor_pop();
}

/* 0:6997 - Show what was saved or drawn on the hidden screen. */
void screen_show_area(int16_t left, int16_t top, int16_t right, int16_t bottom)
{
    Rect area;

    area.left = left;
    area.top = top;
    area.right = right;
    area.bottom = bottom;
    cursor_push(0);
    if (graphics_display == 6)
        copy_tandy_page(4, 6, &area);
    else
        screen_copy_area(&hidden_screen, &visible_screen, &area, area.left, area.top);
    cursor_pop();
}
