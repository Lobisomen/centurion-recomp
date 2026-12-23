#include "../game/game.h"

/* 0:01b6 */
void color_set(int16_t color, int16_t red, int16_t green, int16_t blue)
{
    vga_color(color, red, green, blue);
}

/* 0:979e - Set all 256 colors, from a table with three bytes for each. */
void colors_load(const uint8_t *colors)
{
    vga_colors(colors);
}
