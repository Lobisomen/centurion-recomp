/* The large blocks of memory, for pictures and sounds. In the original they came from DOS. */
#include "../game/game.h"

enum { BLOCK_COUNT = 256, UNIT = 16, READ_BEYOND = 16 };   /* picture_to_planes may read a little too much */

static struct {
    uint8_t *start;
    size_t size;
} blocks[BLOCK_COUNT];

/* 0:866a */
uint8_t *large_block_reserve(uint16_t units)
{
    for (int i = 0; i < BLOCK_COUNT; i++)
        if (blocks[i].start == NULL) {
            blocks[i].size = (size_t)units * UNIT + READ_BEYOND;
            return blocks[i].start = calloc(1, blocks[i].size);
        }
    return NULL;
}

/* 0:86b8 - The original got the segment of a block, which any place inside of it has. */
void large_block_free(const uint8_t *inside)
{
    for (int i = 0; i < BLOCK_COUNT; i++)
        if (blocks[i].start && inside >= blocks[i].start && inside < blocks[i].start + blocks[i].size) {
            free(blocks[i].start);
            blocks[i].start = NULL;
            return;
        }
}

/* How much there is from this place to the end of its block. Only here; the original never asked. */
size_t large_block_rest(const uint8_t *inside)
{
    for (int i = 0; i < BLOCK_COUNT; i++)
        if (blocks[i].start && inside >= blocks[i].start && inside < blocks[i].start + blocks[i].size)
            return (size_t)(blocks[i].start + blocks[i].size - inside);
    return 0;
}
