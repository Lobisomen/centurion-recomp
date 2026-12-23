#include "game.h"

/* 0:3588 */
uint8_t key_wait(void)
{
    uint8_t key;

    do
        key = key_poll();
    while (key == 0);
    return key;
}
