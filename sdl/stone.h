#ifndef STONE_H
#define STONE_H

#include <SDL3/SDL.h>

/* stone.c - the look of the boxes in the game, for our own windows. All places are counted in points as large as those of
 * the game, from the corner that stone_begin has set. */
enum { BLACK = 0x000000, DARK = 0x555555, DIM = 0x707070, FLAT = 0x808080, GRAY = 0xAAAAAA, WHITE = 0xFFFFFF, RED = 0x8B1A1A,
       LIGHT_RED = 0xD05050 };

void stone_begin(SDL_Renderer *renderer, float left, float top);
void stone_fill(int x, int y, int wide, int high, uint32_t color);
void stone_text(const char *text, int x, int y, uint32_t color);
void stone_heading(const char *text, int x, int y);     /* white, with a shadow */
void stone_box(int x, int y, int wide, int high);
void stone_groove(int x, int y, int wide);
void stone_button(int x, int y, int wide, int high, const char *name, bool chosen);
char *stone_shorten(const char *text, int room);        /* without its middle if it is too wide; for SDL_free */

#endif
