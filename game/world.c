#include "game.h"

/* 0:2a05 - Sea zone next to a province, or NO_AREA if it has no coast. */
uint8_t province_sea_zone(uint8_t province)
{
    uint8_t zone = 0xff;

    if (map_links[province][0] >= 27 && map_links[province][0] != 0xff)
        zone = map_links[province][0];
    return zone;
}

/* 0:6c4a - MOOD_REBELLIOUS to MOOD_CONTENT, one step for every 25 points. */
uint16_t province_mood(uint16_t province)
{
    int16_t mood;

    mood = (provinces[province].loyalty + (provinces[province].favor - provinces[province].unrest)) / 25;
    if (mood < 0)
        return 0;
    return mood > 3 ? 3 : mood;
}

/* 0:7302 - Promote the player if there is enough prestige. A rank is never lost, except that the
 * highest one is out of reach while any province is still free. */
void rank_update(void)
{
    uint8_t earned;
    uint16_t province;

    for (earned = 0; earned != 8; earned++)
        if (rank_prestige[earned] >= prestige)
            break;
    if (rank < earned)
        rank = earned;
    if (rank == 8)
        for (province = 0; province < 27; province++)
            if (provinces[province].status == 0) {
                rank = 7;
                break;
            }
}

/* 0:7354 - Prestige stays between 0 and 256. */
void prestige_change(int16_t change)
{
    if (change >= 0)
        prestige = add_capped(prestige, change, 256);
    else
        prestige = subtract_floored(prestige, absolute(change), 0);
}
