/* What the game uses of the C library, and small functions for what is not the same everywhere. */
#ifndef LIBRARY_H
#define LIBRARY_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The game counts in 16 bits, so these do as well. */
int16_t text_length(const char *text);
int16_t to_upper(int16_t letter);
int16_t absolute(int16_t number);
char *int_to_text(int16_t number, char *to);
char *long_to_text(int32_t number, char *to);
void text_to_upper(char *text);
void text_erase(char *text);            /* sets every letter to 0 */
int16_t text_compare(const char *a, const char *b);     /* large and small letters count as the same */

#undef min
#undef max
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))

#endif
