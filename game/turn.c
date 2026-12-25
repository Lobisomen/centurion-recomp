#include "game.h"

/* 0:09ba - The player's turn is over: all forces rest, the provinces pay and may rebel, the other
 * nations act, and something unexpected may happen. The tribute for the report at the end of the
 * campaign is not what the provinces have paid. The original adds what a 28th province would have
 * paid, likely because that line should be in the loop. A letter of some text is in that place, so
 * every turn counts for the same number of talents. With looks_are_fixed, it is what they have paid. */
void turn_end(void)
{
    uint16_t talents = 0;
    uint16_t n, growth, kept;
    int16_t full, favor;
    int8_t unrest;

    cursor_push(CURSOR_KEEP);
    reputation = add_capped(reputation, 5, 100);
    if (games_wanted[0])
        provinces[0].unrest = add_capped(provinces[0].unrest, 15, 100);
    else if (games_wanted[1])
        provinces[games_province].unrest = add_capped(provinces[games_province].unrest, 15, 100);
    for (n = 0; n < 12; n++)
        if (legions[n].type != 0xff) {
            legions[n].status = FORCE_READY;
            legions[n].morale = add_capped(legions[n].morale, 2, 99);
            if (legions[n].fleet == 0xff) {
                legions[n].infantry = add_capped(legions[n].infantry, 100, legion_infantry_full[legions[n].type]);
                if (legions[n].type)
                    legions[n].cavalry = add_capped(legions[n].cavalry, 10, legion_cavalry_full[legions[n].type]);
            }
        }
    for (n = 0; n < 3; n++)
        if (fleets[n].status != 0xff)
            fleets[n].status = FORCE_READY;
    for (n = 0; n < 27; n++) {
        provinces[n].status_turns++;
        if (provinces[n].status == 0 || n == 0) {
            provinces[n].infantry = add_capped(provinces[n].infantry, 100, provinces[n].infantry_full);
            provinces[n].cavalry = add_capped(provinces[n].cavalry, 25, provinces[n].cavalry_full);
        }
        if (provinces[n].status) {
            growth = provinces[n].manpower_full / 40;
            if (growth < 50)
                growth = 50;
            provinces[n].manpower = add_capped(provinces[n].manpower, growth, provinces[n].manpower_full);
            full = provinces[n].income * provinces[n].status / 4;
            unrest = provinces[n].unrest;
            switch (provinces[n].tribute_level) {
            case 0:
                provinces[n].tribute = 0;
                unrest = subtract_floored(unrest, 10, 0);
                break;
            case 1:
                provinces[n].tribute = full / 4;
                unrest = subtract_floored(unrest, 5, 0);
                break;
            case 2:
                provinces[n].tribute = full / 2;
                unrest = add_capped(unrest, 5, 100);
                break;
            case 3:
                provinces[n].tribute = full * 3 / 4;
                unrest = add_capped(unrest, 10, 100);
                break;
            case 4:
                provinces[n].tribute = full;
                unrest = add_capped(unrest, 20, 100);
                break;
            }
            if (provinces[n].agreed_level < provinces[n].tribute_level) {
                if (reputation < 15)
                    reputation = 0;
                else
                    reputation -= 15;
                provinces[n].unrest = add_capped(provinces[n].unrest, 30, 100);
            }
            provinces[(uint16_t)n].unrest = unrest < 1 ? 1 : unrest;
            provinces[n].full_tribute = full;
            /* the compiler turns the - 50 * x / y into + x * -50 / y */
            kept = (uint16_t)(50 * provinces[n].manpower) / provinces[n].manpower_full + 50 - provinces[n].tribute * 50 / (full + 1);
            if (n == 0)
                favor = (int32_t)reputation * kept * prestige / 25500;
            else
                favor = (uint16_t)((uint32_t)(reputation * provinces[n].status) * kept) / 400;
            favor = favor < 1 ? 1 : favor;
            favor = favor > 99 ? 99 : favor;
            provinces[n].favor = favor;
            province_check_rebellion(n);
            if (provinces[n].status && provinces[0].status) {
                talents += provinces[n].tribute;
                if ((uint8_t)(25 * provinces[n].status) < reputation && provinces[n].status_turns > 5 && province_mood(n) >= 2) {
                    provinces[n].status_turns = 0;
                    provinces[n].status++;
                    if (provinces[n].status > 4)
                        provinces[n].status = 4;
                    else
                        prestige_change(1);
                }
            }
        }
    }
    foreign_forces_act();
    if (reputation > 75)
        prestige_change(1);
    rank_update();
    turn_number++;
    cursor_pop();
    map_show(0xff);
    treasury += talents;
    /* The original adds provinces[n].tribute here, and n is 27, which is one province too many. In its memory, that byte
     * is the first letter "l" of "Restless". */
    campaign_totals.tribute += looks_are_fixed() ? talents : *(uint8_t *)text_at(0x55E1);
    if (turn_number > 4)
        event_happen(talents);
}

/* 0:0d13 - The people of a province rebel if their unrest is stronger than loyalty and favor
 * together. Rome loses the province, unless a legion there beats them. That brings back the
 * prestige but not the reputation, and the province is only an occupied one after it. */
void province_check_rebellion(uint16_t province)
{
    uint16_t part;
    int16_t n;

    if ((int8_t)(provinces[province].unrest - provinces[province].loyalty) > provinces[province].favor) {
        reputation = reputation * (5 - provinces[province].status) / 4;
        if (province > 5)
            prestige_change(-5);
        else if (province == 2)
            prestige_change(-30);
        else
            prestige_change(-15);
        provinces[province].status = 0;
        provinces[province].was_lost = 0xff;
        provinces[province].infantry = 20 * provinces[province].unrest + provinces[province].manpower;
        provinces[province].cavalry = 0;
        for (n = 0; n < 12; n++)
            if (legions[n].province == province) {
                rebellion_words[1] = area_names[province];
                roman_numeral(legions[n].number);
                rebellion_words[4] = legions[n].name;
                strcpy(file_buffer, rebellion_words[0]);
                for (part = 1; part < 6; part++)
                    strcat(file_buffer, rebellion_words[part]);
                message_show(file_buffer);
                cursor_hide();
                program_disk_wait();
                if (land_battle_run(province, n, 0xff)) {
                    provinces[province].status = 1;
                    provinces[province].was_lost = 0;
                    if (bugs_are_fixed())       /* see talks_hold */
                        provinces[province].agreed_level = TRIBUTE_LEVEL_MOST;
                    if (province > 5)
                        prestige_change(5);
                    else if (province == 2)
                        prestige_change(30);
                    else
                        prestige_change(15);
                    break;
                }
                legion_destroy(n);
                map_show(province);
            }
        if (provinces[province].was_lost == 0) {
            revolt_words[1] = area_names[province];
            strcpy(file_buffer, revolt_words[0]);
            for (part = 1; part < 3; part++)
                strcat(file_buffer, revolt_words[part]);
            message_show(file_buffer);
        } else {
            fleets_rebuild_foreign(province);
            rebels_words[1] = area_names[province];
            strcpy(file_buffer, rebels_words[0]);
            for (part = 1; part < 3; part++)
                strcat(file_buffer, rebels_words[part]);
            message_show(file_buffer);
        }
    }
}

/* 0:4c44 - What the other nations do in a turn: their armies move on, a new one may come, and they
 * get more men. */
void foreign_forces_act(void)
{
    uint16_t n, men, invader, type, count;
    int16_t nation;

    if (turn_number >= 5) {
        for (n = 0; n < 11; n++)
            if (invaders[n].army.active)
                invader_advance(n);
        great_invasion_chance = add_capped(great_invasion_chance, 10, 50);
        if ((uint8_t)random_below(100) < great_invasion_chance) {
            great_nation_invade();
            great_invasion_chance = 10;
        } else {
            count = 0;
            for (n = 0; n < 27; n++)
                if (provinces[n].status)
                    count++;
            if ((uint8_t)random_below(100) < random_invasion_chance[count / 5])
                invader_create_random();
        }
        for (n = 0; n < 11; n++)
            if (invaders[n].army.active) {
                nation = invaders[n].army.nation;
                invaders[n].army.infantry = provinces[nation].infantry_full > (uint16_t)(invaders[n].army.infantry + 100) ?
                    invaders[n].army.infantry + 100 : provinces[nation].infantry_full;
                invaders[n].army.cavalry = provinces[nation].cavalry_full > (uint16_t)(invaders[n].army.cavalry + 20) ?
                    invaders[n].army.cavalry + 20 : provinces[nation].cavalry_full;
            }
        for (n = 3; n < 6; n++)
            if (fleets[n].status != 0xff) {
                invader = n + 8;
                type = foreign_fleet_type[n - 3];
                men = (uint16_t)(invaders[invader].army.infantry + 100) > 8000 ? 8000 : invaders[invader].army.infantry + 100;
                if (fleets[n].ships[type] < foreign_fleet_size[n - 3])
                    fleets[n].ships[type]++;
                men = (uint16_t)(ship_capacity[type] * fleets[n].ships[type]) > men ? men : ship_capacity[type] * fleets[n].ships[type];
                invaders[invader].army.infantry = men;
                fleets[n].men_per_ship = men / fleets[n].ships[type];
            }
    }
}
