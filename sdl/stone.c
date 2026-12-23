/* What our own windows are drawn with. It looks like the boxes in the game, but none of it is taken from there. */
#include "stone.h"
#include "pc.h"

static SDL_Renderer *renderer;
static float corner_x, corner_y;

void stone_begin(SDL_Renderer *with, float left, float top)
{
    renderer = with;
    corner_x = left;
    corner_y = top;
}

static void set_color(uint32_t color)
{
    SDL_SetRenderDrawColor(renderer, (uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color, SDL_ALPHA_OPAQUE);
}

void stone_fill(int x, int y, int wide, int high, uint32_t color)
{
    set_color(color);
    SDL_RenderFillRect(renderer, &(SDL_FRect){ corner_x + (float)x, corner_y + (float)y, (float)wide, (float)high });
}

void stone_text(const char *text, int x, int y, uint32_t color)
{
    set_color(color);
    font_draw(renderer, text, corner_x + (float)x, corner_y + (float)y);
}

void stone_heading(const char *text, int x, int y)
{
    stone_text(text, x + 1, y + 1, DARK);
    stone_text(text, x, y, WHITE);
}

/* The same lines as in draw_box of the game: white above, dark at the sides, black below, and corners cut at an angle */
void stone_box(int x, int y, int wide, int high)
{
    stone_fill(x, y, wide, high, GRAY);
    for (int i = 0; i < 2; i++) {
        stone_fill(x + i, y + i, 1, high - 2 * i, DARK);
        stone_fill(x + wide - 1 - i, y + i, 1, high - 2 * i, DARK);
        stone_fill(x + i, y + high - 1 - i, wide - 2 * i, 1, BLACK);
        stone_fill(x + i, y + i, wide - 2 * i, 1, WHITE);
    }
    stone_fill(x + 3, y + 3, wide - 6, high - 6, DARK);
    stone_fill(x + 4, y + 4, wide - 8, high - 8, GRAY);
}

void stone_groove(int x, int y, int wide)
{
    stone_fill(x, y, wide, 1, DARK);
    stone_fill(x, y + 1, wide, 1, WHITE);
}

void stone_button(int x, int y, int wide, int high, const char *name, bool chosen)
{
    enum { LETTERS = 7 };                       /* how high they are */

    stone_fill(x, y, wide, high, BLACK);
    stone_fill(x + 1, y + 1, wide - 2, high - 2, chosen ? RED : DARK);
    stone_fill(x + 1, y + 1, wide - 2, 1, chosen ? LIGHT_RED : WHITE);
    stone_text(name, x + (wide - font_width(name)) / 2, y + (high - LETTERS) / 2, WHITE);
}

char *stone_shorten(const char *text, int room)
{
    size_t size = SDL_strlen(text), half = size / 2;
    char *shorter = SDL_strdup(text);

    while (shorter && font_width(shorter) > room && half > 1) {
        const char *rest = text + size - --half;

        while (half > 1 && (text[half] & 0xC0) == 0x80)
            half--;
        while ((*rest & 0xC0) == 0x80)          /* not in the middle of a letter */
            rest++;
        SDL_free(shorter);
        if (SDL_asprintf(&shorter, "%.*s...%s", (int)half, text, rest) < 0)
            shorter = NULL;
    }
    return shorter;
}
