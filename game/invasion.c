#include "game.h"

/* 0:4afa - A Roman fleet that wants to enter a sea zone fights the armies that are crossing it, one
 * after the other, until it does not win. If both sides lose all their ships, that counts as a
 * victory. */
int16_t invaders_fight_at_sea(uint8_t sea_zone, uint8_t fleet)
{
    int16_t won = -1;
    uint16_t invader;

    for (invader = 0; invader < 11; invader++)
        if (invaders[invader].army.active && invaders[invader].area == sea_zone) {
            invasion_announce(invader, sea_zone, 0, fleet_names[fleet]);
            program_disk_wait();
            invader_embark(invader);
            if (!(naval_battle_run(fleet, 6) & 2)) {
                won = 0;
                break;
            }
        }
    return won;
}

/* 0:4b5f - A legion that wants to enter a province fights all the armies there, one after the
 * other. It does so even after a defeat. */
int16_t invaders_fight_on_land(uint16_t province, uint16_t legion)
{
    int16_t won = -1;
    uint16_t invader;

    for (invader = 0; invader < 11; invader++)
        if (invaders[invader].army.active && invaders[invader].area == province) {
            invasion_announce(invader, province, legions[legion].number, legions[legion].name);
            program_disk_wait();
            if (land_battle_run(province, legion, invader))
                invaders[invader].army.active = 0;
            else
                won = 0;
        }
    return won;
}

/* 0:4bcc - Tell the player that an army has arrived in an area, and which legion or fleet is there
 * to fight it. Fleets have no number (0). */
void invasion_announce(uint16_t invader, uint16_t area, uint16_t number, char *name)
{
    uint16_t part;

    invasion_words[1] = area_names[invaders[invader].army.nation];
    invasion_words[3] = area_names[area];
    roman_numeral(number);
    invasion_words[6] = name;
    invasion_words[8] = area >= 27 ? invasion_words[10] : invasion_words[9];
    strcpy(file_buffer, invasion_words[0]);
    for (part = 1; part < 9; part++)
        strcat(file_buffer, invasion_words[part]);
    message_show(file_buffer);
}

/* 0:4f47 - The turn of an invading army: it moves by one area, if the Romans there do not stop it.
 * An army that has been in Italy since its last turn goes home, unless it wanders around. The
 * original then sends it on all the same, to whatever area is left in memory, so that a Roman fleet
 * there may have to fight an army that is gone. Here nothing more happens. */
void invader_advance(uint16_t invader)
{
    uint8_t other, next_distance, distance;
    uint16_t from, area, link;
    uint16_t count;
    uint8_t choices[8];
    char text[80];

    from = invaders[invader].area;
    if (invaders[invader].wandering == 1) {
        for (count = link = 0; link < 8; link++) {
            other = map_links[from][link];
            if (other != 0xff)
                choices[count++] = other;
        }
        area = choices[random_below(count)];
    } else if (from) {
        if (from < 27)
            distance = provinces[from].distance;
        else
            distance = sea_zone_distance[from - 27];
        count = 0;
        for (link = 0; link < 8; link++) {
            other = map_links[from][link];
            if (other != 0xff) {
                if (other < 27)
                    next_distance = provinces[other].distance;
                else
                    next_distance = sea_zone_distance[other - 27];
                if (distance > next_distance)
                    choices[count++] = other;
            }
        }
        area = choices[random_below(count)];
    } else {
        invaders[invader].army.active = 0;
        return;
    }
    if (area < 27) {
        if (area == 0) {
            legions[12].morale = provinces[0].morale;
            legions[12].type = 2;
            legions[12].fleet = 0xff;
            legions[12].home_province = legions[12].met_elephants = legions[12].status = legions[12].province = legions[12].number = 0;
        }
        for (link = 0; link < 12; link++)
            if (legions[link].type != 0xff && legions[link].province == area) {
                invasion_announce(invader, area, legions[link].number, legions[link].name);
                program_disk_wait();
                if (land_battle_run(area, link, invader)) {
                    invaders[invader].army.active = 0;
                    break;
                }
            }
        if (area == 0 && invaders[invader].army.active && provinces[area].status != 0) {
            strcpy(text, "The Marauding Army of ");
            strcat(text, area_names[invaders[invader].army.nation]);
            strcat(text, "\nMeets the Roman Garrison");
            message_show(text);
            other = legions[12].commander;
            if (other == 0xff || commanders[other].status != 0)
                legion_appoint_commander(12);
            legions[12].infantry = provinces[0].infantry;
            legions[12].cavalry = provinces[0].cavalry;
            program_disk_wait();
            if (land_battle_run(0, 12, invader)) {
                provinces[0].infantry = legions[12].infantry;
                provinces[0].cavalry = legions[12].cavalry;
                invaders[invader].army.active = 0;
            }
        }
        if (invaders[invader].army.active) {
            for (link = 0; link < 12; link++)
                if (legions[link].province == area)
                    legion_destroy(link);
            invaders[invader].area = area;
            if (area < 27 && provinces[area].status != 0) {
                reputation = reputation * (5 - provinces[area].status) / 4;
                provinces[area].was_lost = 0xff;
                provinces[area].status = 0;
                fleets_rebuild_foreign(area);
                if (area > 5)
                    prestige_change(-5);
                else if (area == 2)
                    prestige_change(-30);
                else
                    prestige_change(-15);
            }
        }
    } else {
        invaders[invader].area = area;
        for (other = 0; other < 3; other++)
            if (fleets[other].status != 0xff && fleets[other].sea_zone == area) {
                invasion_announce(invader, area, 0, fleet_names[other]);
                program_disk_wait();
                invader_embark(invader);
                link = naval_battle_run(other, 6);
                if (link & 2)
                    break;
                if (link & 4)
                    fleet_retreat(other);
            }
    }
}

/* 0:5264 - A beaten Roman fleet leaves its sea zone for a neighbouring one that is not further away
 * from Rome and has no foreign fleet. If there is none, the fleet is lost. */
void fleet_retreat(uint8_t fleet)
{
    uint8_t area, target, zone, distance;
    uint16_t link, other;
    int16_t found = 0;

    zone = fleets[fleet].sea_zone;
    distance = sea_zone_distance[zone - 27];
    for (link = 0; link < 8; link++) {
        area = map_links[zone][link];
        if (area != 0xff && area >= 27 && sea_zone_distance[area - 27] <= distance) {
            target = area;
            for (other = 3; other < 6; other++)
                if (area == fleets[other].sea_zone && fleets[other].status != 0xff)
                    target = 0xff;
            if (target != 0xff) {
                fleets[fleet].sea_zone = target;
                fleets[fleet].status = 1;
                area = fleets[fleet].legion;
                if (area != 0xff)
                    legions[area].province = target;
                found = -1;
                break;
            }
        }
    }
    if (found == 0) {
        message_show("Your fleet has\nnowhere to retreat\nand is destroyed!");
        fleets[fleet].status = 0xff;
        if (fleets[fleet].legion != 0xff)
            legion_destroy(fleets[fleet].legion);
    }
}
