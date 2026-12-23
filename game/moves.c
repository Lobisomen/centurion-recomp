#include "game.h"

/* 0:2b3e - Let the player choose a neighbouring sea zone, and send a fleet there. The map is shown
 * again at the end; the pointer goes to the chosen zone, even if the fleet did not get there. */
void fleet_sail(uint8_t fleet)
{
    uint8_t area, legion, from, shown = 0xff;
    int16_t done = 0;
    uint16_t n;

    from = fleets[fleet].sea_zone;
    cursor_push(CURSOR_HIDE);
    for (n = 0; n < 8; n++) {
        area = map_links[from][n];
        if (area >= 27 && area != 0xff)
            sprite_draw(fleet_target_sprite, map_places[area].x, map_places[area].y);
    }
    cursor_show();
    while (!done) {
        click_end();
        if (click_wait() == 0) {
            if (last_key == 27)
                done = -1;
        } else {
            area = map_area_at(mouse_position.x, mouse_position.y);
            if (area == from)
                done = -1;
            if (area >= 27 && area != 0xff)
                for (n = 0; n < 8; n++)
                    if (map_links[from][n] == area) {
                        fleets[fleet].status = FORCE_MOVED;
                        program_disk_wait();
                        if (invaders_fight_at_sea(area, fleet) && foreign_fleets_fight(area, fleet) == 1) {
                            fleets[fleet].sea_zone = area;
                            legion = fleets[fleet].legion;
                            if (legion != 0xff)
                                legions[legion].province = area;
                        }
                        done = -1;
                        shown = area;
                        break;
                    }
        }
    }
    map_show(shown);
    cursor_pop();
}

/* 0:3828 - Let the player choose where a legion goes: to a neighbouring province, or on board of a
 * fleet off the coast. It has then acted in this turn, even if it did not get there. The map is
 * shown again at the end. */
void legion_march(uint8_t legion)
{
    uint8_t area, next, fleet, from, shown = 0xff;
    int16_t done = 0;
    uint16_t n, number;
    uint8_t fleets_there[8];

    from = legions[legion].province;
    cursor_push(CURSOR_HIDE);
    for (n = 0; n < 8; n++) {
        fleets_there[n] = 0xff;
        next = map_links[from][n];
        if (next < 27)
            sprite_draw(legion_target_sprite, map_places[next].x, map_places[next].y);
        if (from < 27)
            for (number = 0; number < 3; number++)
                if (next == fleets[number].sea_zone && fleets[number].status != 0xff && fleets[number].legion == 0xff) {
                    fleets_there[n] = number;
                    sprite_draw(legion_target_sprite, map_places[next].x - 3, map_places[next].y - 4);
                    break;
                }
    }
    cursor_show();
    while (!done) {
        click_end();
        if (click_wait() == 0) {
            if (last_key == 27)
                break;
        } else {
            area = map_area_at(mouse_position.x, mouse_position.y);
            if (area == from)
                done = -1;
            for (n = 0; n < 8; n++)
                if (map_links[from][n] == area) {
                    fleet = fleets_there[n];
                    if (fleet != 0xff && legion_embark(fleet, legion, from)) {
                        fleets[fleet].legion = legion;
                        legions[legion].fleet = fleet;
                        legions[legion].status = FORCE_MOVED;
                        legions[legion].province = area;
                        done = -1;
                    }
                    if (area < 27) {
                        legions[legion].status = FORCE_MOVED;
                        sound_stop();
                        if (invaders_fight_on_land(area, legion)) {
                            if (provinces[area].status == 0) {
                                done = talks_hold(area, legion);
                                if (done) {
                                    if (area > 5)
                                        prestige_change(5);
                                    else if (area == 2)
                                        prestige_change(30);
                                    else
                                        prestige_change(15);
                                }
                            } else
                                done = -1;
                            if (done) {
                                shown = legions[legion].province = area;
                                if (from >= 27)
                                    legions[legion].fleet = fleets[legions[legion].fleet].legion = 0xff;
                            }
                        } else
                            shown = from;
                        done = -1;
                    }
                }
        }
    }
    map_show(shown);
    cursor_pop();
}
