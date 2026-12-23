#include "../game/game.h"

/* 0:075a - The time of day, as the number of ticks since midnight. The upper half comes first. */
void clock_read(void)
{
    bios_clock(random_state);
}

/* 0:076b - Random number from 0 to limit - 1. Two simple generators with swapped constants, combined with XOR. */
uint16_t random_below(uint16_t limit)
{
    random_state[0] = (uint16_t)(random_state[0] * 0x7ABDu + 0x1B0F);
    random_state[1] = (uint16_t)(random_state[1] * 0x1B0Fu + 0x7ABD);
    return (uint16_t)((uint32_t)(random_state[0] ^ random_state[1]) * limit >> 16);
}
