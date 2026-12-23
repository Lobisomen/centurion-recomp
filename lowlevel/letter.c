#include "pixels.h"

/* 0:8d82 - Draw a letter, from the space to character 127. It becomes a sprite with two colors, and the transparent one
 * must not be the color of the text. */
void text_draw_letter(uint8_t letter, int16_t x, int16_t y)
{
    uint8_t number = letter - ' ', color = text_color & 15, transparent = sprite_mask_color & 15;
    int glyph_bytes = font.height << font.wide, row_bytes = 1 << font.wide;
    const uint8_t *glyph = font.pixels + (uint8_t)(number << font.wide) * font.height;
    uint8_t *to = letter_sprite.pixels;

    letter_sprite.height = font.height;
    letter_sprite.width = font.widths[number];
    if (letter_sprite.width == 0)
        return;
    letter_sprite.palette = text_color >> 8 & 0x3F;
    if (transparent == color)
        transparent ^= 15;
    letter_sprite.transparent = transparent;
    y += font.tops[number];
    if (graphics_display == DISPLAY_EGA) {
        letter_sprite.row_bytes = row_bytes;
        for (int plane = 0; plane <= EGA_PLANES; plane++, to += glyph_bytes)    /* the last one is the mask */
            if ((color | 0x10) >> plane & 1)
                memcpy(to, glyph, glyph_bytes);
            else
                memset(to, 0, glyph_bytes);
    } else {
        letter_sprite.row_bytes = (letter_sprite.width + 1) >> 1;
        for (int row = 0; row < font.height; row++, glyph += row_bytes) {
            unsigned bits = (unsigned)(glyph[0] << 8 | glyph[row_bytes - 1]);

            for (int i = 0; i < letter_sprite.row_bytes; i++, bits <<= 2)
                *to++ = (bits & 0x8000 ? color : transparent) << 4 | (bits & 0x4000 ? color : transparent);
        }
    }
    sprite_draw(&letter_sprite, x, y);
}
