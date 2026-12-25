#include "game.h"

/* 5:b110 - A Roman fleet fights the foreign fleets in a sea zone, one after the other, until it
 * does not win. Returns whether none of them is left. */
int16_t foreign_fleets_fight(uint8_t sea_zone, uint8_t roman_fleet)
{
    int16_t won = 1;
    uint8_t fleet;

    for (fleet = 3; fleet < 6; fleet++)
        if (fleets[fleet].sea_zone == sea_zone && fleets[fleet].status != 0xff)
            if (!(naval_battle_run(roman_fleet, fleet) & 2)) {
                won = 0;
                break;
            }
    return won;
}

/* 5:b15a - Two fleets fight. One ship of each meets the other in a duel, and the player steers the
 * Roman one. If one of them sinks or the enemy flees, the fleets fight on until one of them is
 * gone. If the Romans leave, both are left. For the return value see naval_battle.h. Original
 * quirk: if the player does not choose a flagship, the cursor_pop is missing. */
uint16_t naval_battle_run(uint8_t roman_fleet, uint8_t enemy_fleet)
{
    uint8_t army;
    uint16_t type, retreat, attackers, escapes, sunk, result, roman_ships, enemy_ships;
    int16_t done = 0;

    escapes = sunk = result = 0;
    cursor_push(0);
    ship_type[1] = flagship_choose(roman_fleet);
    if (ship_type[1] == 0xff)
        return 4;
    for (type = 0; type < 3; type++) {
        roman_hit_remainder[type] = 0;
        if (fleets[enemy_fleet].ships[type])
            ship_type[0] = type;
    }
    ship_condition[1] = ship_start_condition[ship_type[1]];
    ship_condition[0] = ship_start_condition[ship_type[0]];
    if (naval_battle_open()) {
        campaign_counts.sea_battles++;
        fleets[enemy_fleet].ships[ship_type[0]]--;
        ship_men[0] = ship_capacity[ship_type[0]];
        army = fleets[enemy_fleet].legion;
        if (army != 0xff)
            ship_courage[0] = invaders[army].army.morale;
        else
            ship_courage[0] = provinces[fleets[enemy_fleet].home_province].morale;
        ship_courage[0] += enemy_courage_bonus[difficulty[3]];
        fleets[roman_fleet].ships[ship_type[1]]--;
        ship_men[1] = ship_capacity[ship_type[1]];
        army = fleets[roman_fleet].legion;
        if (army != 0xff)
            ship_courage[1] = legions[army].morale;
        else {
            ship_men[1] >>= 1;
            ship_courage[1] = provinces[fleets[roman_fleet].home_province].morale;
        }
        ship_courage[1] += roman_courage_bonus[difficulty[3]];
        naval_scene_draw(roman_fleet, enemy_fleet);
        visible_screen.clip.bottom = hidden_screen.clip.bottom = draw_target.clip.bottom = 185;
        while (done == 0) {
            ship_distance = distance_between(ship_positions[1].y, ship_positions[1].x, ship_positions[0].y, ship_positions[0].x);
            ship_bearing[1] = heading_to(&ship_positions[1], &ship_positions[0]);
            ship_bearing[0] = ship_bearing[1] - 8;
            ship_bearing[0] &= 15;
            keys_for_fight(FIGHT_NAVAL);
            retreat = naval_keys();
            enemy_ship_decide();
            ship_steer(1);
            ship_steer(0);
            ship_change_speed(1);
            ship_change_speed(0);
            ship_move(1);
            ship_move(0);
            if (escapes == 0)
                escapes = ships_keep_in_sea();
            ship_update_bounds(1);
            ship_update_bounds(0);
            ships_find_rammer();
            attackers = ships_ram();
            long_shot_fly(1);
            long_shot_fly(0);
            ship_fire_close(1);
            ship_fire_close(0);
            close_shot_fly(1);
            close_shot_fly(0);
            if (timer_elapsed(8) > losses_delay) {
                timer_start(8);
                naval_battle_round(roman_fleet, enemy_fleet);
                losses_delay = (random_below(9) + 2) * 72;
            }
            if (timer0_elapsed() > 2) {
                timer0_start();
                draw_color = 9;
                sea_draw(0, 0, 319, 185);
                ships_glide_record();
                ships_draw();
                attackers |= ship_lower_ramp(1);
                attackers |= ship_lower_ramp(0);
                missiles_draw(1);
                missiles_draw(0);
                naval_draw_status();
                naval_draw_totals(roman_fleet, enemy_fleet);
                screen_flip();
                ships_glide_show();
            }
            if (ship_condition[1] == 0 || ship_condition[0] == 0)
                done = -1;
            else if (attackers) {
                sound_play(16);
                ships_fight(roman_fleet, enemy_fleet, attackers);
                done = -1;
            } else if (retreat) {
                done = -1;
                escapes = retreat;
            } else if (escapes & 4) {
                keys_for_fight(FIGHT_NONE);
                sound_play(13);
                ships_glide_end();
                screen_save_scene();
                screen_flip_end();
                draw_color = 9;
                sea_draw(0, 0, 319, 185);
                font = normal_font;
                if (question_ask("The tides of battle sweep\nyour flag ships apart.\nDo you wish to re-engage?")) {
                    escapes = 0;
                    naval_battle_reset();
                    naval_scene_draw(roman_fleet, enemy_fleet);
                } else
                    done = -1;
            } else if (escapes & 8)
                done = -1;
        }
        keys_for_fight(FIGHT_NONE);
        sound_play(13);
        if (ship_condition[1] == 0) {
            sunk |= 1;
            campaign_totals.roman_ships_sunk++;
        }
        if (ship_condition[0] == 0) {
            sunk |= 2;
            campaign_totals.enemy_ships_sunk++;
        }
        if (!(sunk & 1))
            fleets[roman_fleet].ships[ship_type[1]]++;
        if (!(sunk & 2))
            fleets[enemy_fleet].ships[ship_type[0]]++;
        speed_name_time = 0;
        ships_glide_end();
        naval_draw_status();
        screen_save_scene();
        ships_separate(sunk);
        naval_pictures_free();
        flagships_sink(sunk);
        screen_save_scene();
        screen_flip_end();
        if (escapes == 8)
            ship_condition[0] = 0;
        if (ship_condition[1] == 0 || ship_condition[0] == 0) {
            while (naval_battle_round(roman_fleet, enemy_fleet) == 0)
                ;
            naval_draw_totals(roman_fleet, enemy_fleet);
        }
        roman_ships = enemy_ships = 0;
        for (type = 0; type < 3; type++) {
            roman_ships += fleets[roman_fleet].ships[type];
            enemy_ships += fleets[enemy_fleet].ships[type];
        }
        if (roman_ships && enemy_ships)
            result = 4;
        else {
            if (roman_ships == 0) {
                fleets[roman_fleet].status = 0xff;
                if (fleets[roman_fleet].legion != 0xff)
                    legion_destroy(fleets[roman_fleet].legion);
                result |= 1;
            }
            if (enemy_ships == 0) {
                fleets[enemy_fleet].status = 0xff;
                army = fleets[enemy_fleet].legion;
                if (army != 0xff)
                    invaders[army].army.active = 0;
                result |= 2;
            }
        }
        report_words[0] = fleet_names[roman_fleet];
        report_words[2] = fleet_names[enemy_fleet];
        report_words[4] = area_names[fleets[enemy_fleet].sea_zone];
        naval_report_show(sunk, escapes, result);
        sea_end();
        naval_sounds_free();
    }
    cursor_pop();
    return result;
}
