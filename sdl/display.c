/* The display cards: their memory, their colors, and the picture that comes from both. */
#include "pc.h"
#include "../game/game.h"

enum { VGA = 2, EGA = 4, TANDY = 6 };           /* graphics_display */
enum { PLANE_SIZE = 0x10000, PLANES = 4, EGA_ROW = SCREEN_COLUMNS / 8 };
enum { TANDY_SIZE = 0x8000, TANDY_ROW = SCREEN_COLUMNS / 2, TANDY_BANK = 0x2000, TANDY_BANKS = 4 };

/* A place on an EGA is one in the first plane; the same place in the others is a whole number of planes further. */
static uint8_t memory[PLANES][PLANE_SIZE];
static const uint8_t *ega_start = memory[0];

/* The pages of a Tandy have 16 KB, and a picture needs two of them: 4 and 5, or 6 and 7. The pair to draw on is always
 * at the same address, in `memory`; while it is not there, a pair is here. */
static uint8_t tandy_pairs[2][TANDY_SIZE];
static int tandy_drawn = 1, tandy_shown = 1;    /* 0 = pages 4 and 5 */

static uint32_t colors[256];
static bool changed;                            /* something that the memory does not tell */

/* ---- Colors. Each part has 6 bits; the 8 bits of today get the upper two again below them. */

void vga_color(uint8_t number, uint8_t red, uint8_t green, uint8_t blue)
{
    uint32_t color = 0;

    for (const uint8_t *part = (uint8_t[]){ red, green, blue }, *end = part + 3; part < end; part++)
        color = color << 8 | (*part << 2 & 0xFC) | (*part >> 4 & 3);
    changed |= colors[number] != color;
    colors[number] = color;
}

void vga_colors(const uint8_t *table)
{
    for (int i = 0; i < 256; i++, table += 3)
        vga_color((uint8_t)i, table[0], table[1], table[2]);
}

/* ---- Not on a real card either: colors that go round by themselves */

static struct {
    uint8_t first, count;
    uint32_t ticks, waited;
} turning;

void vga_colors_turn(uint8_t first, uint8_t count, uint16_t ticks)
{
    turning.first = first;
    turning.count = count;
    turning.ticks = ticks;
    turning.waited = 0;
}

void display_tick(uint32_t ticks)
{
    if (!turning.ticks)
        return;
    for (turning.waited += ticks; turning.waited >= turning.ticks; turning.waited -= turning.ticks) {
        uint32_t *color = &colors[turning.first], last = color[turning.count - 1];

        SDL_memmove(color + 1, color, (turning.count - 1U) * sizeof *color);
        *color = last;
        changed = true;
    }
}

/* What the BIOS sets with a new mode: first the 16 colors of the EGA, with one bit each for red, green, blue and light.
 * Dark yellow has less green, which makes it brown. Then come 16 grays. The other colors of a VGA are only there after
 * the game has set them. */
static void set_first_colors(void)
{
    static const uint8_t grays[] = { 0, 5, 8, 11, 14, 17, 20, 24, 28, 32, 36, 40, 45, 50, 56, 63 };

    for (int i = 0; i < 16; i++) {
        int light = i & 8 ? 21 : 0;

        vga_color((uint8_t)i, (uint8_t)((i & 4 ? 42 : 0) + light), (uint8_t)((i & 2 ? i == 6 ? 21 : 42 : 0) + light),
                  (uint8_t)((i & 1 ? 42 : 0) + light));
        vga_color((uint8_t)(i + 16), grays[i], grays[i], grays[i]);
    }
}

/* ---- Modes */

void display_detect(void)
{
    display_kind = 8;
    display_problem = 0;
    ega_backgrounds_start = 0xFFFF;             /* an EGA would have all its memory, 256 KB */
}

uint8_t *graphics_mode_show(void)
{
    SDL_zeroa(memory);
    set_first_colors();
    changed = true;
    return memory[0];
}

void text_mode_show(void)
{
}

/* ---- EGA */

uint8_t ega_read(const uint8_t *place, int plane)
{
    return place[plane * PLANE_SIZE];
}

void ega_write(uint8_t *place, int plane, uint8_t byte)
{
    place[plane * PLANE_SIZE] = byte;
}

void ega_screen_show(const uint8_t *place)
{
    ega_start = place;
}

/* ---- Tandy */

int16_t tandy_pages_reserve(void)
{
    return 0;
}

void tandy_page_register(uint8_t value)
{
    int draw = value >> 4 & 1;

    tandy_shown = value >> 1 & 1;
    if (draw != tandy_drawn) {
        SDL_memcpy(tandy_pairs[tandy_drawn], memory, TANDY_SIZE);
        SDL_memcpy(memory, tandy_pairs[draw], TANDY_SIZE);
        tandy_drawn = draw;
    }
}

/* ---- Not on a real card: for something that is only there for a while */

static uint8_t kept[PLANES][PLANE_SIZE];

void display_keep(void)
{
    SDL_memcpy(kept, memory, sizeof kept);
}

void display_restore(void)
{
    SDL_memcpy(memory, kept, sizeof kept);
}

/* ---- The monitor */

static void ega_row(int row, uint8_t *numbers)
{
    size_t start = (size_t)(ega_start - memory[0]) + (size_t)row * EGA_ROW;

    for (int column = 0; column < SCREEN_COLUMNS; column++) {
        size_t place = (start + (size_t)column / 8) % PLANE_SIZE;

        numbers[column] = 0;
        for (int plane = PLANES; plane-- > 0;)
            numbers[column] = (uint8_t)(numbers[column] << 1 | (memory[plane][place] >> (~column & 7) & 1));
    }
}

static void tandy_row(int row, uint8_t *numbers)
{
    const uint8_t *page = tandy_shown == tandy_drawn ? memory[0] : tandy_pairs[tandy_shown];
    const uint8_t *bytes = &page[row % TANDY_BANKS * TANDY_BANK + row / TANDY_BANKS * TANDY_ROW];

    for (int column = 0; column < SCREEN_COLUMNS; column++)
        numbers[column] = column % 2 ? bytes[column / 2] & 15 : bytes[column / 2] >> 4;
}

bool monitor_picture(const uint32_t **picture)
{
    static uint8_t last[SCREEN_ROWS][SCREEN_COLUMNS];
    static uint32_t pixels[SCREEN_ROWS][SCREEN_COLUMNS];
    bool all = changed, any = changed;

    for (int row = 0; row < SCREEN_ROWS; row++) {
        uint8_t numbers[SCREEN_COLUMNS];

        if (graphics_display == EGA)
            ega_row(row, numbers);
        else if (graphics_display == TANDY)
            tandy_row(row, numbers);
        else
            SDL_memcpy(numbers, &memory[0][row * SCREEN_COLUMNS], sizeof numbers);
        if (!all && SDL_memcmp(numbers, last[row], sizeof numbers) == 0)
            continue;
        SDL_memcpy(last[row], numbers, sizeof numbers);
        for (int column = 0; column < SCREEN_COLUMNS; column++)
            pixels[row][column] = colors[numbers[column]];
        any = true;
    }
    changed = false;
    *picture = pixels[0];
    return any;
}

/* ---- Sprites that the window draws. Their pixels are as sprite_draw explains. */

static uint32_t sprite_pixel(const Sprite *sprite, int column, int row)
{
    const uint8_t *bytes = sprite->pixels + row * sprite->row_bytes;
    int plane_size = sprite->height * sprite->row_bytes, number = 0;

    if (graphics_display == EGA) {
        for (int plane = 0; plane <= PLANES; plane++)
            number |= (bytes[plane * plane_size + column / 8] >> (~column & 7) & 1) << plane;
        return number >> PLANES ? 0xFF000000 | colors[number & 15] : 0;
    }
    number = column % 2 ? bytes[column / 2] & 15 : bytes[column / 2] >> 4;
    if (number == sprite->transparent)
        return 0;
    return 0xFF000000 | colors[graphics_display == TANDY ? number : picture_palettes[sprite->palette][number]];
}

static void sprite_pixels(const Sprite *sprite, uint32_t *pixels, int wide)
{
    for (int row = 0; row < sprite->height; row++)
        for (int column = 0; column < sprite->width; column++)
            pixels[(row + 1) * wide + column + 1] = sprite_pixel(sprite, column, row);
}

bool monitor_cursor(uint32_t pixels[CURSOR_ROOM][CURSOR_ROOM])
{
    if (!cursor_shape || !cursor_shape->pixels || cursor_shape->width > CURSOR_ROOM - 2 || cursor_shape->height > CURSOR_ROOM - 2)
        return false;
    SDL_memset(pixels, 0, CURSOR_ROOM * sizeof *pixels);
    sprite_pixels(cursor_shape, pixels[0], CURSOR_ROOM);
    return true;
}

uint32_t *monitor_sprite(const Sprite *sprite, int *wide, int *high)
{
    uint32_t *pixels;

    *wide = sprite->width + 2;
    *high = sprite->height + 2;
    pixels = SDL_calloc((size_t)*wide * (size_t)*high, sizeof *pixels);
    if (pixels)
        sprite_pixels(sprite, pixels, *wide);
    return pixels;
}
