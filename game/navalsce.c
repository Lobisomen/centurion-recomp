#include "game.h"

/* 5:bed7 - Draw the sea with both ships, and the status display below it. This is done when the
 * duel starts, and again if it goes on after the ships have lost each other. All timers start here.
 * The next pictures are drawn on the hidden screen. */
void naval_scene_draw(uint8_t roman_fleet, uint8_t enemy_fleet)
{
    timer_start_all();
    ships_glide_begin();
    draw_color = 9;
    sea_draw(0, 0, 319, 185);
    draw_color = COLOR_BLACK;
    draw_horizontal(0, 186, 319);
    draw_color = menu_color;
    draw_filled(0, 187, 319, 199);
    text_color = COLOR_BLACK;
    font = small_font;
    text_draw_centered("SHIPS", 159, 187);
    naval_draw_status();
    naval_draw_totals(roman_fleet, enemy_fleet);
    ship_draw(1);
    ship_draw(0);
    screen_save_area(0, 0, 319, 199);
    screen_flip();
}

/* 5:c1b5 - Give the water its colors as they are at first. Only VGA can change the colors. The game
 * never uses it. */
void water_colors_set(void)
{
    uint16_t number;

    if (graphics_display == 2) {
        retrace_wait();
        for (number = 0; number < 11; number++)
            color_set(water_screen_colors[number], water_colors[number].red, water_colors[number].green, water_colors[number].blue);
    }
}

/* 5:c1e4 - Let the water glitter: when it is time, every color moves on by one place. */
void water_colors_move(void)
{
    uint16_t color;

    if (water_moved_at + 4 < timer_ticks) {
        water_steps[0]++;
        if (water_steps[0] > 5)
            water_steps[0] = 0;
        water_steps[1]++;
        if (water_steps[1] > 4)
            water_steps[1] = 0;
        retrace_wait();
        for (color = 0; color < 6; color++)
            color_set(water_screen_colors[(int16_t)(water_steps[0] + color) % 6], water_colors[color].red,
                      water_colors[color].green, water_colors[color].blue);
        for (color = 0; color < 5; color++)
            color_set(water_screen_colors[(int16_t)(water_steps[1] + color) % 5 + 6], water_colors[color + 6].red,
                      water_colors[color + 6].green, water_colors[color + 6].blue);
        water_moved_at = timer_ticks;
    }
}
