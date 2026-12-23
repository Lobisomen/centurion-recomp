#include "../game/game.h"

/* 0:04b8 - Copy entry number `index` out of a text block. A block starts with a list of 16-bit offsets, counted from
 * the start of the block. An entry runs from its own offset to the next one, so the list has one more offset than
 * there are entries. No terminator is added. */
void text_table_copy(char *to, uint16_t index, const ArchiveItem *table)
{
    uint16_t offsets[2];

    memcpy(offsets, table->data + index * 2, sizeof offsets);
    memcpy(to, table->data + offsets[0], (uint16_t)(offsets[1] - offsets[0]));
}

/* 0:04fa */
int16_t add_capped(int16_t value, int16_t amount, int16_t maximum)
{
    int16_t sum = (int16_t)(value + amount);

    return min(sum, maximum);
}

/* 0:050f */
int16_t subtract_floored(int16_t value, int16_t amount, int16_t minimum)
{
    int16_t rest = (int16_t)(value - amount);

    return max(rest, minimum);
}

/* 0:0524 - Draw a square of 3 x 3 pixels around a point. */
void draw_square(int16_t x, int16_t y)
{
    for (int row = -1; row <= 1; row++)
        draw_horizontal(x - 1, y + row, x + 1);
}

/* 0:054a - Zero counts as positive. */
int16_t same_sign(int16_t a, int16_t b)
{
    return (int16_t)(~(a ^ b) & 0x8000);
}
