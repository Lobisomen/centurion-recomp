/* Both functions are correct while distances stay below 256; larger ones wrap around. On a 320 x 200 screen a far
 * corner can therefore count as a hit. */
#include "../game/game.h"

static uint16_t square_16(int distance)
{
    return (uint16_t)((uint32_t)distance * (uint32_t)distance);
}

/* 0:05b0 */
int16_t circle_contains(int16_t x, int16_t y, const Circle *circle)
{
    uint16_t distance = square_16(circle->x - x) + square_16(circle->y - y);

    return distance <= square_16(circle->radius) ? TRUE : FALSE;
}

/* 0:05ed */
int16_t circles_touch(const Circle *a, const Circle *b)
{
    uint16_t distance = square_16(a->x - b->x) + square_16(a->y - b->y);

    return distance <= square_16(a->radius + b->radius) ? TRUE : FALSE;
}
