#include "game.h"

/* 0:1e96 - At the end of a turn. If nobody asks for games, an event comes in one turn out of five.
 * `tribute` is what the provinces have paid this turn. */
void event_happen(uint16_t tribute)
{
    char number[18];
    int8_t talents;
    uint16_t percent, cavalry, infantry, ships, lost, left, sunk, fleet, count;
    int16_t event, found, legion, place, other;
    uint16_t nothing;
    uint16_t type;

    nothing = percent = 0;
    games_ask();
    if (games_wanted[0] == 0 && games_wanted[1] == 0 && (int16_t)random_below(100) < 20) {
        found = 0;
        while (found == 0) {
            event = random_below(19);
            if (event_effects[event].repeats == 0 && event_happened[event] == 0)
                found = -1;
            if (event_effects[event].repeats == 1)
                found = -1;
        }
        event_happened[event] = -1;
        switch (event) {
        default:
            strcpy(file_buffer, event_texts[event]);
            break;
        case 0:
            percent = 10;
            /* fall through */
        case 1:
            percent += random_below(10);
            for (fleet = sunk = 0; fleet < 3; fleet++)
                if (fleets[fleet].status != 0xff && fleets[fleet].sea_zone < 34) {
                    for (left = type = 0; (int16_t)type < 3; type++) {
                        ships = fleets[fleet].ships[type];
                        if (ships) {
                            lost = (uint16_t)((uint32_t)ships * percent) / 100;
                            if (lost == 1)
                                lost = 2;
                            sunk += lost;
                            fleets[fleet].ships[type] -= lost;
                            left += fleets[fleet].ships[type];
                        }
                    }
                    legion = fleets[fleet].legion;
                    if (legion != 0xff) {
                        legion_fit_aboard(fleet, legion, &cavalry, &infantry);
                        legions[legion].cavalry = cavalry;
                        legions[legion].infantry = infantry;
                        fleets[fleet].men_per_ship = (uint16_t)(cavalry * 4 + infantry) / left;
                    }
                }
            if (sunk != 0) {
                strcpy(file_buffer, event_words[0]);
                if (event == 0)
                    strcat(file_buffer, event_words[2]);
                else
                    strcat(file_buffer, event_words[3]);
                strcat(file_buffer, int_to_text(sunk, number));
                strcat(file_buffer, event_words[1]);
            } else {
                nothing = -1;
            }
            break;
        case 2:
            strcpy(file_buffer, event_texts[event]);
            strcat(file_buffer, rank_names[rank + 1]);
            strcat(file_buffer, ".");
            break;
        case 3:
            count = 0;
            for (other = 0; other < 12; other++)
                if (legions[other].type != 0xff)
                    count++;
            if (count == 0)
                nothing = -1;
            else {
                legion = random_below(0);
                other = 0;
                for (place = 0; place < 12; place++)
                    if (legion == other) {
                        legion = place;
                        break;
                    }
                for (other = 0; other < 12; other++)
                    if (legions[legion].province == legions[other].province)
                        legions[other].infantry -= legions[other].infantry / 10;
                strcpy(file_buffer, event_words[4]);
                strcat(file_buffer, area_names[legions[legion].province]);
                strcat(file_buffer, event_words[5]);
            }
            break;
        }
        if (nothing == 0) {
            prestige_change(event_effects[event].prestige);
            talents = event_effects[event].talents;
            if (talents == -128)
                treasury -= tribute / 2;
            else if (talents == 127)
                treasury -= tribute;
            else if (talents < 0) {
                if (absolute(talents) < treasury)
                    treasury -= absolute(talents);
                else
                    treasury = 0;
            } else
                treasury += talents;
            message_show(file_buffer);
        }
    }
}
