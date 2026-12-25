#include "game.h"

/* 5:bdd5 - How many opponents a boarded ship's men strike down in one round: each man needs two
 * lucky throws, one below `percent` and one below 25. */
uint16_t boarding_losses(uint16_t ship, uint8_t percent)
{
    uint16_t man, losses;

    for (man = losses = 0; man < ship_men[ship]; man++)
        if (random_below(100) < percent && random_below(100) < 25)
            losses++;
    return losses;
}

/* 5:c9cd - Move the close shot of a ship by 6 pixels, when it is time. At the end of its flight it
 * can hit up to 10 men. */
void close_shot_fly(uint16_t ship)
{
    uint16_t timer, other, chance, killed, number;
    int16_t way;

    timer = ship * 8 + 1;
    if (close_shot_state[ship] && timer_elapsed(timer) > 8) {
        if (close_shot_steps[ship] <= 0)
            close_shot_state[ship] = 0;
        else {
            close_shot_steps[ship] -= 6;
            way = heading_dx(missile_heading[ship + 2]) * 6;
            way += missile_fraction[ship + 2].x;
            missile_fraction[ship + 2].x = way & 255;
            missile_positions[ship + 2].x += way / 256;
            if (way < 0)
                missile_fraction[ship + 2].x = -missile_fraction[ship + 2].x;
            way = heading_dy(missile_heading[ship + 2]) * 6;
            way += missile_fraction[ship + 2].y;
            missile_fraction[ship + 2].y = way & 255;
            missile_positions[ship + 2].y += way / 256;
            if (way < 0)
                missile_fraction[ship + 2].y = -missile_fraction[ship + 2].y;
            if (close_shot_steps[ship] <= 0) {
                other = ship ^ 1;
                if (close_shot_hits(other)) {
                    chance = other == 0 ? close_shot_chance[0][difficulty[3]] : close_shot_chance[1][difficulty[3]];
                    for (number = killed = 0; number < 10; number++)
                        if (random_below(100) < chance)
                            killed++;
                    if (ship_men[other] > killed)
                        ship_men[other] -= killed;
                    else
                        ship_men[other] = 0;
                }
            }
            if (missile_positions[ship + 2].x <= 0 || missile_positions[ship + 2].x >= 319 || missile_positions[ship + 2].y <= 0 || missile_positions[ship + 2].y >= 185)
                close_shot_state[ship] = 0;
        }
        timer_start(timer);
    }
}

/* 5:cb3b - Move the long shot of a ship by 15 pixels, when it is time. It can only hit at the end
 * of its flight. Then it sets the other ship on fire. */
void long_shot_fly(uint16_t ship)
{
    uint16_t timer, other, distance, number;
    int16_t hit;
    int8_t damage;

    timer = ship * 8 + 1;
    hit = 0;
    if (long_shot_state[ship] && timer_elapsed(timer) > 6) {
        if (long_shot_state[ship] == 1) {
            long_shot_frame[ship]++;
            if ((int8_t)long_shot_frame[ship] > 57)
                long_shot_state[ship] = 0;
        } else {
            long_shot_frame[ship] ^= 16;
            long_shot_steps[ship] -= 15;
            if (long_shot_steps[ship] > 0) {
                missile_move(ship, 15);
                if (missile_positions[ship].x <= 0 || missile_positions[ship].x >= 319 || missile_positions[ship].y <= 0 || missile_positions[ship].y >= 185)
                    long_shot_state[ship] = 0;
            } else {
                distance = long_shot_steps[ship] + 15;
                other = ship ^ 1;
                for (number = 0; number < distance; number++) {
                    missile_move(ship, 1);
                    if (ship_contains(missile_positions[ship].x, missile_positions[ship].y, other)) {
                        hit = -1;
                        break;
                    }
                }
                if (hit) {
                    damage = other == 0 ? long_shot_damage[0][difficulty[3]] : long_shot_damage[1][difficulty[3]];
                    ship_condition[other] -= damage;
                    ship_men[other] = subtract_floored(ship_men[other], random_below(damage * 2), 0);
                    ship_burning[other] = random_below(50) + 10;
                    long_shot_state[ship] = 0;
                } else {
                    long_shot_state[ship] = 1;
                    long_shot_frame[ship] = 51;
                }
            }
        }
        timer_start(timer);
    }
}

/* 5:cdc0 - Damage when the ships collide: more for a fast and a large ship, half as much from
 * straight ahead or behind. If they meet head-on, both are damaged. Returns a flag for each ship
 * that has rammed the other, 1 << ship. Slow ships can do less than no damage. The original does
 * not expect that: the number repairs the other ship, or, if it was to be halved, sinks it. With
 * bugs_are_fixed, such a ship does no damage. */
uint16_t ships_ram(void)
{
    uint16_t other, result;
    int8_t angle;
    uint8_t damage, row;
    int16_t planned;

    result = 0;
    if (ships_touch()) {
        angle = ship_heading[ramming_ship] - ship_heading[other = ramming_ship ^ 1];
        angle = absolute(angle);
        row = ramming_ship == 1 ? difficulty[3] : 2;
        planned = random_below(16) + ship_hit_chance[row][ship_type[ramming_ship]] * ship_speed_setting[ramming_ship] - 8;
        damage = planned < 0 && bugs_are_fixed() ? 0 : planned;
        if (angle <= 2 || angle >= 14)
            damage >>= 1;
        ship_condition[other] -= damage;
        ship_men[other] = subtract_floored(ship_men[other], random_below(damage), 0);
        result = ship_boards[ramming_ship];
        if (angle >= 6 && angle <= 10) {
            ship_condition[ramming_ship] -= damage;
            ship_men[ramming_ship] = subtract_floored(ship_men[ramming_ship], random_below(damage), 0);
            result |= ship_boards[other];
        }
    }
    return result;
}

/* 5:da7a - One round of losses for the two fleets behind the ships on the screen: the men, all
 * other ships and the ship on the screen get their throws. Returns whether one of the fleets is
 * destroyed. */
int16_t naval_battle_round(uint8_t roman_fleet, uint8_t enemy_fleet)
{
    uint8_t legion, chance;
    uint16_t ships, throws, type, number;

    roman_men_total = enemy_men_total = roman_ship_total = enemy_ship_total = hits_on_enemy = hits_on_romans = 0;
    legion = fleets[roman_fleet].legion;
    if (legion != 255) {
        roman_men_total = legions[legion].infantry + legions[legion].cavalry;
        for (number = 0; number < roman_men_total; number += 500)
            if (random_below(100) <= 5)
                hits_on_enemy++;
    }
    for (type = 0; type < 3; type++) {
        ships = fleets[roman_fleet].ships[type];
        roman_ship_total += ships;
        chance = ship_hit_chance[difficulty[3]][type];
        if (ship_condition[1] == 0)
            chance = sunk_ship_hit_chance[difficulty[3]][type];
        for (number = 0; number < ships; number++)
            if (random_below(100) <= chance)
                hits_on_enemy++;
    }
    if (roman_ship_total) {
        throws = flagship_throws[difficulty[3]];
        for (number = 0; number < throws; number++)
            if ((int16_t)random_below(100) <= ship_condition[1] / 4)
                hits_on_enemy++;
    }
    legion = fleets[enemy_fleet].legion;
    if (legion != 255) {
        enemy_men_total = invaders[legion].army.cavalry + invaders[legion].army.infantry;
        for (number = 0; number < enemy_men_total; number += 500)
            if (random_below(100) <= 5)
                hits_on_romans++;
    }
    enemy_ship_total = fleets[enemy_fleet].ships[ship_type[0]];
    chance = ship_hit_chance[2][ship_type[0]];
    if (ship_condition[0] == 0)
        chance = sunk_ship_hit_chance[2][ship_type[0]];
    for (number = 0; number < enemy_ship_total; number++)
        if (random_below(100) <= chance)
            hits_on_romans++;
    if (enemy_ship_total)
        for (number = 0; number < 4; number++)
            if ((int16_t)random_below(100) <= ship_condition[0] / 4)
                hits_on_romans++;
    if (roman_ship_total)
        roman_fleet_lose_ships(roman_fleet);
    if (enemy_ship_total)
        enemy_fleet_lose_ships(enemy_fleet);
    for (type = roman_ship_total = enemy_ship_total = 0; type < 3; type++) {
        roman_ship_total += fleets[roman_fleet].ships[type];
        enemy_ship_total += fleets[enemy_fleet].ships[type];
    }
    if (roman_ship_total && enemy_ship_total)
        return 0;
    return -1;
}

/* 5:dd58 - Sink Roman ships and drown the legion on board. The hits are spread over the three
 * types of ship; what is left over counts in the next round. `left`, `sunk` and `hits` are used
 * again for the cavalry, the men and the infantry. */
void roman_fleet_lose_ships(uint8_t fleet)
{
    uint16_t left, lost, sunk, hits, type;
    uint8_t legion;

    if (roman_ship_total) {
        legion = fleets[fleet].legion;
        sunk = 0;
        for (type = 0; type < 3; type++) {
            left = fleets[fleet].ships[type];
            hits = (uint32_t)((uint32_t)left * hits_on_romans) + roman_hit_remainder[type];
            lost = hits / roman_ship_total;
            roman_hit_remainder[type] = hits % roman_ship_total;
            if (left >= lost)
                left -= lost;
            else {
                lost = fleets[fleet].ships[type];
                left = 0;
            }
            fleets[fleet].ships[type] = left;
            sunk += lost;
        }
        if (sunk) {
            campaign_totals.roman_ships_sunk += sunk;
            if (roman_men_total) {
                left = legions[legion].cavalry;
                lost = legions[legion].infantry;
                sunk = fleets[fleet].men_per_ship * sunk;
                hits = (uint16_t)((uint32_t)sunk * left) / roman_men_total / 4;
                if (hits <= left)
                    left -= hits;
                else {
                    hits = left;
                    left = 0;
                }
                legions[legion].cavalry = left;
                sunk -= hits;
                if (sunk <= lost)
                    lost -= sunk;
                else {
                    sunk = lost;
                    lost = 0;
                }
                legions[legion].infantry = lost;
                campaign_totals.legionaries_killed += (uint16_t)(sunk + hits);
            }
        }
    }
}

/* 5:de7b - The same for the enemy. Only ships of the type that is fighting are sunk. `ships` and
 * `sunk` are used again for the cavalry and for the men. */
void enemy_fleet_lose_ships(uint8_t fleet)
{
    uint16_t ships, sunk, infantry, elephants, cavalry_lost, elephants_lost;
    uint8_t crew;

    crew = fleets[fleet].legion;
    ships = fleets[fleet].ships[ship_type[0]];
    sunk = hits_on_enemy;
    if (ships >= sunk)
        ships -= sunk;
    else {
        sunk = ships;
        ships = 0;
    }
    fleets[fleet].ships[ship_type[0]] = ships;
    if (sunk) {
        campaign_totals.enemy_ships_sunk += sunk;
        if (enemy_men_total) {
            ships = invaders[crew].army.cavalry;
            infantry = invaders[crew].army.infantry;
            elephants = invaders[crew].army.elephants;
            sunk = fleets[fleet].men_per_ship * sunk;
            elephants_lost = (uint16_t)((uint32_t)sunk * elephants) / enemy_men_total / 8;
            if (elephants_lost <= elephants)
                elephants -= elephants_lost;
            else {
                elephants_lost = elephants;
                elephants = 0;
            }
            invaders[crew].army.elephants = elephants;
            sunk -= elephants_lost;
            cavalry_lost = (uint16_t)((uint32_t)sunk * ships) / enemy_men_total / 4;
            if (cavalry_lost <= ships)
                ships -= cavalry_lost;
            else {
                cavalry_lost = ships;
                ships = 0;
            }
            invaders[crew].army.cavalry = ships;
            sunk -= cavalry_lost;
            if (sunk <= infantry)
                infantry -= sunk;
            else {
                sunk = infantry;
                infantry = 0;
            }
            invaders[crew].army.infantry = infantry;
            campaign_totals.enemies_killed += (uint16_t)(sunk + elephants_lost + cavalry_lost);
        }
    }
}
