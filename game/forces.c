#include "game.h"

/* 0:2685 - Is a foreign fleet in the sea next to this province? */
int16_t foreign_fleet_off_coast(uint8_t province)
{
    int16_t found = 0;
    uint8_t fleet;

    for (fleet = 3; fleet < 6; fleet++)
        if (map_links[province][0] == fleets[fleet].sea_zone && fleets[fleet].status != 0xff)
            found = -1;
    return found;
}

/* 0:2d5e - List the Roman fleets in a sea zone; returns how many there are. */
uint8_t fleets_in_zone(uint8_t sea_zone)
{
    uint8_t count;
    uint16_t fleet;

    count = roman_fleet_total = zone_fleets_ready = 0;
    for (fleet = 0; fleet < 3; fleet++)
        if (fleets[fleet].status != 0xff) {
            roman_fleet_total++;
            if (fleets[fleet].sea_zone == sea_zone) {
                zone_fleets[count++] = fleet;
                if (fleets[fleet].status == 0)
                    zone_fleets_ready++;
            }
        }
    return count;
}

/* 0:3a30 - How much of a legion a fleet can take on board. Horses go first, and each needs as much
 * room as 4 men. Returns how many men and horses stay behind. */
uint16_t legion_fit_aboard(int16_t fleet, int16_t legion, uint16_t *cavalry, uint16_t *infantry)
{
    uint16_t type, room, left;
    uint32_t capacity = 0;

    for (left = type = 0; type < 3; type++) {
        capacity += (uint32_t)fleets[fleet].ships[type] * ship_capacity[type];
    }
    if (capacity >= 10000)
        capacity = 10000;
    *cavalry = legions[legion].cavalry;
    *infantry = legions[legion].infantry;
    room = capacity;
    if ((uint16_t)(*cavalry * 4) >= room) {
        left = *cavalry - room / 4;
        *cavalry = room / 4;
        room = 0;
    } else
        room -= *cavalry * 4;
    if (*infantry >= room) {
        left += *infantry - room;
        *infantry = room;
    }
    return left;
}

/* 0:3f42 - List the legions in a province; returns how many there are. */
uint8_t legions_in_province(uint8_t province)
{
    uint8_t count;
    uint16_t legion;

    count = legion_total = province_legions_ready = 0;
    for (legion = 0; legion < 12; legion++)
        if (legions[legion].type != 0xff) {
            legion_total++;
            if (legions[legion].province == province) {
                province_legions[count++] = legion;
                if (legions[legion].status == 0)
                    province_legions_ready++;
            }
        }
    return count;
}

/* 0:4814 - Remove a legion. Its commander becomes available again unless he is dead, and the fleet
 * that carried it is empty. The original does not check for a legion without a commander and would
 * then change unrelated memory. */
void legion_destroy(uint16_t legion)
{
    legions[legion].type = 0xff;
    if (commanders[legions[legion].commander].status != 2)
        commanders[legions[legion].commander].status = 1;
    legions[legion].province = 0xff;
    if (legions[legion].fleet != 0xff)
        legions[legion].fleet = fleets[legions[legion].fleet].legion = 0xff;
}

/* 0:4dd5 - One of the great nations attacks, from turn 5 on. If its army is still in the field, any
 * other province does. */
void great_nation_invade(void)
{
    uint16_t period, chance, nation, total;

    period = min((uint16_t)(turn_number - 5) >> 3, 4);
    chance = random_below(100);
    for (nation = total = 0; nation < 7; nation++) {
        total += invasion_chance[period][nation];
        if (total > chance)
            break;
    }
    if (invaders[nation].army.active)
        invader_create_random();
    else {
        invaders[nation].wandering = 0;
        invader_create(nation, great_nation_area[nation], great_nation_province[nation]);
    }
}

/* 0:4e4d - Raise an army in a random free province; half of them wander around. If four such armies
 * are active already, the original forgets to choose a slot and uses whatever number is left in
 * memory. Here nothing happens then. */
void invader_create_random(void)
{
    uint16_t number, slot = 11, province;
    int16_t any_free = 0;

    for (number = 7; number < 11; number++)
        if (invaders[number].army.active == 0) {
            slot = number;
            break;
        }
    if (slot < 11) {
        for (number = 1; number < 27; number++)
            if (provinces[number].status == 0)
                any_free = -1;
        if (any_free) {
            do
                province = random_below(26) + 1;
            while (provinces[province].status != 0);
            if (random_below(10) > 4)
                invaders[slot].wandering = 0;
            else
                invaders[slot].wandering = 1;
            invader_create(slot, province, province);
        }
    }
}

/* 0:4ee1 - Raise an invading army in a free province. It copies the province's army at full
 * strength. `nation` can differ: Carthage also attacks from Spain. */
void invader_create(uint16_t slot, uint16_t province, uint16_t nation)
{
    if (provinces[province].status == 0) {
        invaders[slot].area = province;
        invaders[slot].army.nation = nation;
        invaders[slot].army.infantry = provinces[province].infantry_full;
        invaders[slot].army.cavalry = provinces[province].cavalry_full;
        invaders[slot].army.elephants = provinces[province].elephants;
        invaders[slot].army.discipline = provinces[province].discipline;
        invaders[slot].army.morale = provinces[province].morale;
        invaders[slot].army.active = -1;
    }
}

/* 0:5344 - Put an invading army on ships of one random type, with one ship in eight to spare. An
 * army too small for a single ship makes the original divide by zero and crash. Here it gets one
 * ship. */
void invader_embark(uint16_t slot)
{
    uint16_t type, load, ships, number;

    type = random_below(3);
    load = (invaders[slot].army.elephants * 2 + invaders[slot].army.cavalry) * 4 + invaders[slot].army.infantry;
    ships = load / ship_capacity[type];
    ships += ships / 8;
    for (number = 0; number < 3; number++)
        if (type == number)
            fleets[6].ships[number] = ships;
        else
            fleets[6].ships[number] = 0;
    fleets[6].sea_zone = invaders[slot].area;
    fleets[6].status = 0;
    fleets[6].legion = slot;
    fleets[6].men_per_ship = load / ships;
}

/* 0:541d - Remove the foreign fleet based in a province. Used when the province becomes Roman. */
void fleets_disband_foreign(uint16_t home_province)
{
    uint16_t fleet;

    for (fleet = 3; fleet < 6; fleet++)
        if (fleets[fleet].home_province == home_province)
            fleets[fleet].status = 0xff;
}

/* 0:5444 - Give a province that is no longer Roman its own fleet back. If nothing is left of it,
 * the new one has only a fifth of the size. */
void fleets_rebuild_foreign(uint16_t home_province)
{
    uint16_t fleet, type, left;

    for (fleet = 3; fleet < 6; fleet++) {
        if (fleets[fleet].home_province == home_province) {
            for (type = left = 0; type < 3; type++) {
                left += fleets[fleet].ships[type];
                fleets[fleet].ships[type] = 0;
            }
            type = foreign_fleet_type[fleet - 3];
            fleets[fleet].ships[type] = foreign_fleet_size[fleet - 3];
            if (left == 0)
                fleets[fleet].ships[type] /= 5;
            fleets[fleet].status = 0;
        }
    }
}

/* 1:b3c7 - At the start of a game: put men on a foreign fleet, as many as fit but at most 8000. */
void foreign_fleet_man(uint16_t fleet)
{
    uint16_t type, slot, ships, men;

    fleets[fleet].legion = slot = fleet + 8;
    invaders[slot].army.nation = fleets[fleet].home_province;
    invaders[slot].area = fleets[fleet].sea_zone;
    invaders[slot].army.elephants = 0;
    invaders[fleet + 8].army.cavalry = 0;
    invaders[slot].army.discipline = provinces[fleets[fleet].home_province].discipline;
    invaders[slot].army.morale = provinces[fleets[fleet].home_province].morale;
    invaders[slot].army.active = -1;
    for (type = 0; type < 3; type++) {
        ships = fleets[fleet].ships[type];
        if (ships) {
            invaders[slot].army.infantry = men = min((uint16_t)(ship_capacity[type] * ships), 8000);
            fleets[fleet].men_per_ship = men / ships;
        }
    }
}
