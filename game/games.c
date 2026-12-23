#include "game.h"

/* 0:21a2 - From turn to turn it gets more likely that people ask for games, but not in Rome and in
 * a province at the same time. Then they ask again every turn until they get them. */
void games_ask(void)
{
    int16_t count;
    uint16_t number;

    if (games_wanted[1] == 0 && (int8_t)random_below(100) < games_chance[0])
        games_wanted[0] = -1;
    if (games_wanted[0] == 0 && (int8_t)random_below(100) < games_chance[1])
        games_wanted[1] = -1;
    games_chance[0] = min(games_chance[0] + 5, 100);
    games_chance[1] = min(games_chance[1] + 5, 100);
    if (games_wanted[0]) {
        if (provinces[0].status == 4)
            message_show("The people of Rome are bored.\nThe citizens demand a gladiator show.");
    } else if (games_wanted[1]) {
        if (games_province == 0) {
            count = 0;
            for (number = 1; number < 27; number++)
                if (provinces[number].status)
                    count++;
            if (count > 0) {
                count = (int8_t)random_below(count);
                games_province = 1;
                for (number = 1; number < 27; number++)
                    if (provinces[number].status) {
                        if (count == 0) {
                            games_province = number;
                            break;
                        }
                        count--;
                    }
            }
        }
        if (games_province) {
            strcpy(file_buffer, "The governor of ");
            strcat(file_buffer, area_names[(int8_t)games_province]);
            strcat(file_buffer, "\nrequests that games be held to\nentertain the populace.  Rome's\nhonor is at stake, and you must\ncomply.");
            message_show(file_buffer);
        } else
            games_wanted[1] = 0;
    }
}

/* 0:3340 - The player pays for games in a province. The dearer they are, the more they calm the
 * people. */
void province_games_choose(uint8_t province)
{
    int16_t done;
    uint16_t item;
    int16_t unrest;

    done = item = 0;
    if (province_games_prices[0] <= treasury) {
        unrest = provinces[province].unrest;
        while (done == 0) {
            menu_draw(&province_games_menu, 1);
            item = menu_choose(&province_games_menu, item);
            if (item > 3)
                break;
            menu_draw_item(&province_games_menu, item, 0);
            if (province_games_prices[item] > treasury) {
                message_show(games_too_dear_text);
                break;
            }
            switch (item) {
            case 0:
                unrest -= 10;
                done = -1;
                break;
            case 1:
                unrest *= 3;
                unrest /= 4;
                done = -1;
                break;
            case 2:
                unrest /= 2;
                done = -1;
                break;
            case 3:
                unrest /= 4;
                done = -1;
                break;
            case 4:
            case 0xff:
                done = -1;
                break;
            }
            if (item < 4) {
                treasury -= province_games_prices[item];
                message_show(games_held_text);
                provinces[province].unrest = max(unrest, 1);
                campaign_counts.games_sponsored++;
                if (games_chance[1] > 10)
                    games_chance[1] = 10;
                if (province == (uint8_t)games_province) {
                    games_wanted[1] = 0;
                    games_province = 0;
                }
            }
            player_status_draw();
            province_status_draw(province);
        }
    } else
        message_show(games_too_dear_text);
}

/* 0:3455 - The player chooses games for the people of Rome. There can be one race and one gladiator
 * show in a turn. Returns whether there was one: then the view of Rome has to be drawn again. */
int16_t rome_games_choose(void)
{
    int16_t held = 0;
    uint16_t item;

    cursor_push(0);
    menu_draw(&rome_games_menu, 1);
    item = menu_choose(&rome_games_menu, 0);
    switch (item) {
    case 0:
        if ((uint16_t)last_race_turn == turn_number)
            message_show("Only One Race Per Turn");
        else if (treasury >= 5) {
            program_disk_wait();
            chariot_race_run();
            held = -1;
        } else
            message_show("You cannot afford to\nenter a chariot race.");
        break;
    case 1:
        if (amphitheatre_built == 0) {
            if (treasury < 50)
                message_show("You need an amphitheatre\nand cannot afford one.");
            else {
                menu_disable(&rome_games_menu);
                if (question_ask("You need an amphitheatre.\nSpend 50 Talents?")) {
                    treasury -= 50;
                    amphitheatre_built = rome_games_menu.active = -1;
                    program_disk_wait();
                    arena_run();
                    held = -1;
                } else
                    menu_enable(&rome_games_menu);
            }
        } else if ((uint16_t)last_show_turn == turn_number)
            message_show("Only One Show Per Turn");
        else {
            program_disk_wait();
            arena_run();
            held = -1;
        }
        break;
    }
    if (held == 0)
        menu_draw_item(&rome_games_menu, item, 0);
    cursor_pop();
    return held;
}
