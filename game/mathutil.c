#include "game.h"

/* 5:c522 */
uint16_t distance_between(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    uint16_t steps = 0;
    int32_t square;

    square = (int32_t)absolute(x1 - x2) * absolute(x1 - x2) + (int32_t)absolute(y1 - y2) * absolute(y1 - y2);
    return square ? square_root(square, &steps) : 0;
}

/* 5:c582 - Square root of a number above 0, rounded to the nearest. Newton's method, starting from
 * a distance that is common on the screen. Adds the number of steps taken to `steps`, which nobody
 * uses. */
uint16_t square_root(uint32_t value, uint16_t *steps)
{
    uint32_t next_error, next, root, error;

    root = 140;
    error = absolute((value - 19600));
    do {
        next = (value / root + root) / 2;
        next_error = absolute((value - next * next));
        if (next_error == error)
            break;
        root = next;
        error = next_error;
        ++*steps;
    } while (*steps != 20);
    next = root + 1;
    if ((uint32_t)absolute((value - next * next)) < error)
        root = next;
    else {
        next = root - 1;
        if ((uint32_t)absolute((value - next * next)) < error)
            root = next;
    }
    return root;
}
