#include "pixels.h"

/* 0:84f8 - Convert a picture from two pixels per byte to the four bit planes of an EGA card, stored one after the
 * other. A fifth plane has ones where the picture is not transparent. Works on 8 pixels at a time. If the rows of the
 * source are not a multiple of 4 bytes, up to 3 bytes too many are read; they end up to the right of the picture.
 * `from` may be in the same block of memory, behind the place for the result or not far enough in front of it to get in
 * the way: everything is read right before it is needed. */
void picture_to_planes(Sprite *picture, const uint8_t *from)
{
    int old_bytes = picture->row_bytes, plane_size, done = 0;

    picture->row_bytes = (picture->width + 7) >> 3;
    plane_size = picture->height * picture->row_bytes;
    for (int row = 0; row < picture->height; row++, from += old_bytes)
        for (int at = 0; at < old_bytes; at += 4, done++) {
            uint8_t planes[EGA_PLANES] = { 0 }, mask = 0;

            for (int i = 0; i < 8; i++) {
                int color = i & 1 ? from[at + i / 2] & 15 : from[at + i / 2] >> 4;

                for (int plane = 0; plane < EGA_PLANES; plane++)
                    planes[plane] |= (color >> plane & 1) << (7 - i);
                if (color != (picture->transparent & 15))
                    mask |= 0x80 >> i;
            }
            for (int plane = 0; plane < EGA_PLANES; plane++)
                picture->pixels[plane * plane_size + done] = planes[plane];
            picture->pixels[EGA_PLANES * plane_size + done] = mask;
        }
}

/* 0:85fe - Exchange the 16 colors of a sprite, for example to change a uniform. */
void sprite_remap_colors(const uint8_t colors[16], Sprite *sprite)
{
    sprite->transparent = colors[sprite->transparent & 15];
    for (int i = 0; i < sprite->height * sprite->row_bytes; i++)
        sprite->pixels[i] = colors[sprite->pixels[i] >> 4] << 4 | colors[sprite->pixels[i] & 15];
}

/* 0:86cc - Free the pixels of a picture. */
void picture_free(const Sprite *sprite)
{
    large_block_free(sprite->pixels);
}

/* Where a byte of a surface is on the screen, or NULL if its row or its memory is not there. The end of a row is followed
 * by the start of another one, and the pointer of the mouse may lie across it. An EGA card has more memory behind the
 * screens. */
static uint8_t *screen_place(const DrawTarget *screen, int y, int byte)
{
    int place, size = graphics_display == DISPLAY_VGA ? screen->width * screen->height : 0x8000;

    if (y < 0 || y >= screen->height)
        return NULL;
    place = screen->row_offsets[y] + byte;
    return place >= 0 && place < size ? screen->pixels + place : NULL;
}

/* 0:86de */
void surface_grab(const DrawTarget *from, const Point *position, const Surface *surface)
{
    int shift = graphics_display == DISPLAY_EGA ? 3 : graphics_display == DISPLAY_TANDY ? 1 : 0;

    for (int row = 0; row < surface->height; row++)
        for (int byte = 0; byte < surface->row_bytes; byte++) {
            const uint8_t *source = screen_place(from, position->y + row, (position->x >> shift) + byte);
            uint8_t *place = surface->pixels + row * surface->row_bytes + byte;

            if (source == NULL)
                continue;
            if (graphics_display == DISPLAY_EGA)
                ega_copy(source, place, 1);
            else
                *place = *source;
        }
}

/* 0:87bc - Draw a surface. The original does not check the left and upper edge.
 *
 * Original quirk: to find what lies beyond the right edge, this adds bytes to pixels. For EGA and Tandy cards, which have
 * several pixels in a byte, it finds too few, and the others are drawn at the left edge, one row further down. The pointer
 * of the mouse gets away with it, because surface_grab has taken the same bytes from there. */
void surface_draw(const DrawTarget *to, const Point *position, const Surface *surface)
{
    int shift = graphics_display == DISPLAY_EGA ? 3 : graphics_display == DISPLAY_TANDY ? 1 : 0;
    int beyond = max(surface->row_bytes + position->x - to->width, 0), rows = min(to->height - position->y, surface->height);
    int bytes = surface->row_bytes - ((beyond + (1 << shift) - 1) >> shift);

    for (int row = 0; row < rows; row++)
        for (int byte = 0; byte < bytes; byte++) {
            uint8_t *place = screen_place(to, position->y + row, (position->x >> shift) + byte);
            const uint8_t *source = surface->pixels + row * surface->row_bytes + byte;

            if (place == NULL)
                continue;
            if (graphics_display == DISPLAY_EGA)
                ega_copy(source, place, 1);
            else
                *place = *source;
        }
}

/* 0:88d3 - Turn a two-pixels-per-byte picture into one byte per pixel, in screen colors. The game loads the packed
 * picture into the second half of the same memory block, one byte too early. The output catches up with the input at the
 * very end, so the last pixel is made from a byte that has just been overwritten. Reading each byte twice keeps that
 * wrong pixel, as in the original. */
void picture_expand(const Sprite *from, Surface *to)
{
    if (from == NULL || to == NULL)
        return;

    const uint8_t *source = from->pixels, *colors = picture_palettes[from->palette];
    uint8_t *place = to->pixels;

    to->row_bytes = from->row_bytes * 2;
    for (int i = 0; i < from->height * from->row_bytes; i++, source++) {
        *place++ = colors[*source >> 4];
        *place++ = colors[*source & 15];
    }
}

/* 0:895d - Copy a picture that has been converted to the memory of an EGA card. */
void picture_planes_copy(const Sprite *from, Surface *to)
{
    if (from == NULL || to == NULL)
        return;

    int plane_size = from->height * from->row_bytes;

    to->row_bytes = from->row_bytes;
    for (int plane = 0; plane < EGA_PLANES; plane++)
        for (int i = 0; i < plane_size; i++)
            ega_write(to->pixels + i, plane, from->pixels[plane * plane_size + i]);
}
