#include "game.h"

/* 4:bc45 - Load the sprites of the race and give every chariot its parts. False if there can be no
 * race. Original quirks: nobody checks the sprites of the men with the stretcher. If only some of
 * the sprites are missing, the others stay in memory. And if the archive cannot be opened, the
 * chariots get the sprites of the last race, which have been freed; but nothing is drawn then. */
int16_t race_sprites_load(void)
{
    Archive archive;
    int16_t opened, number;
    uint8_t part;

    opened = archive_open(0, &archive);
    if (opened) {
        chariot_sprites = sprites_load("race", &archive, 0);
        lap_sprites = sprites_load("laps", &archive, 0);
        medic_sprites = sprites_load("med", &archive, 0);
        archive_close(&archive);
    }
    if (chariot_sprites && lap_sprites)
        for (number = 0; number < 4; number++) {
            part = 0;
            chariot_parts_set(chariot_nodes[number], chariot_part_sprites[number], &part);
        }
    else
        opened = 0;
    return opened;
}

/* 4:bd24 */
void race_sprites_free(void)
{
    sprites_free(medic_sprites);
    sprites_free(lap_sprites);
    sprites_free(chariot_sprites);
}

/* 4:c30e - Everything before the race: loading, meeting the other drivers, buying a chariot,
 * betting, the ceremony, and drawing the screen. False if something is missing or if the player
 * leaves. */
int16_t race_prepare(void)
{
    Sprite circus;
    Archive archive;
    uint16_t sand, places, number, item;
    int16_t ready, loaded;

    ready = 0;
    race_clock = 0;
    if (race_sprites_load() == 0)
        return 0;
    ceremony_load();
    loaded = archive_open(0, &archive);
    if (loaded) {
        loaded = picture_load("circus.cbm", &archive, &circus);
        if (loaded)
            sprite_draw(&circus, 0, 0);
        archive_close(&archive);
    }
    if (loaded == 0) {
        race_sprites_free();
        ceremony_free();
        return 0;
    }
    sound_load(3);
    sound_load(2);
    draw_color = sand = graphics_display == 2 ? 17 : 7;
    draw_filled(0, 61, 319, 199);
    for (number = 0; number < 4; number++) {
        if (turn_number != (uint16_t)drivers_turn)
            driver_create(number);
        chariots[number].racing = -1;
        stamina_changed_at[number] = race_clock;
    }
    drivers_turn = turn_number;
    for (number = 0; number < 3; number++)
        race_draw_driver(number);
    chariots[3].home = 0;
    menu_draw(&chariot_menu, 2);
    while (ready == 0) {
        menu_draw_item(&chariot_menu, item = menu_choose(&chariot_menu, 0), 0);
        if (item <= 2) {
            if (chariot_prices[item] <= treasury) {
                chariots[3].type = item;
                treasury -= chariot_prices[item];
                ready = -1;
                draw_color = sand;
                draw_filled(6, 89, 157, 199);
                race_draw_driver(3);
                message_show("");
            } else
                message_show(race_too_dear_text);
        } else if (question_ask(race_leave_text)) {
            race_cancel(&circus);
            return 0;
        }
    }
    sprite_draw(&circus, 0, 0);
    draw_color = sand;
    draw_filled(0, 61, 319, 199);
    places = random_below(4);
    for (number = 0; number < 4; number++) {
        chariot_set_type(chariots[number].type, number);
        chariots[number].max_speed = 100;
        if (number != 3)
            chariots[number].max_speed = 110;
        chariots[number].stamina = chariot_full_stamina[chariots[number].type];
        chariots[number].pace = chariots[number].speed = chariots[number].max_speed / 3;
        chariots[number].swing = 0;
        chariots[number].wheels = chariot_full_wheels[chariots[number].type];
        chariots[number].laps = laps_driven;
        chariots[number].action = chariots[number].shown_action = 0;
        chariots[number].distance = 16500;
        chariots[number].wreck_age = 0;
        finish_times[number] = 0xffff;
        chariot_positions[number].x = ((uint16_t)(places + number) % 4) * 70;
        chariot_positions[number].y = 100;
    }
    talents_after_bet = treasury;
    drivers_bribed = 0;
    physician_hired = gods_invoked = race_bet = ready = 0;
    while (ready == 0) {
        talents_after_bet = treasury - race_bet;
        player_status_draw();
        province_status_draw(0);
        player_talents_draw(talents_after_bet);
        menu_draw(&race_menu, 1);
        switch (menu_choose(&race_menu, 0)) {
        case 0:
            if (race_bet == 0 && talents_after_bet)
                ready = question_ask("You Have Not Bet\nRace Anyway?") ? -1 : 0;
            else
                ready = -1;
            break;
        case 1:
            race_cheat();
            break;
        case 2:
            race_bet_choose();
            break;
        case 3:
        case 0xff:
            if (question_ask(race_leave_text)) {
                race_cancel(&circus);
                return 0;
            }
            break;
        }
    }
    treasury -= race_bet;
    ceremony_play_arrival();
    sprite_draw(&circus, 0, 0);
    draw_color = sand;
    draw_filled(0, 61, 319, 199);
    if (graphics_display != 2)
        draw_box(1, 171, 318, 198, menu_color);
    else
        draw_box(1, 171, 318, 198, 0);
    draw_frame(11, 180, 127, 189, menu_color);
    draw_frame(196, 176, 312, 184, menu_color);
    draw_frame(196, 185, 312, 193, menu_color);
    font = small_font;
    text_color = COLOR_WHITE;
    text_draw("S", 7, 181);
    text_draw("H", 191, 177);
    text_draw("C", 191, 186);
    font = normal_font;
    race_draw_speed();
    race_draw_wheels();
    race_draw_stamina();
    race_draw_laps();
    screen_save_area(0, 0, 319, 199);
    mouse_move_to(160, 100);
    picture_free(&circus);
    track_map_make();
    draw_to_hidden_screen();
    draw_color = sand;
    draw_filled(0, 61, 319, 170);
    draw_to_visible_screen();
    campaign_counts.races++;
    campaign_counts.games_sponsored++;
    return -1;
}

/* 4:c73f - The player leaves before the race: free everything that has been loaded for it, also the
 * picture of the circus. */
void race_cancel(Sprite *picture)
{
    race_sprites_free();
    ceremony_free();
    picture_free(picture);
    sound_free(2);
    sound_free(3);
}

/* 4:c9e6 - Tell the player the result of the race, with everything that follows from it. If another
 * driver has won, the province that this driver comes from is more content. */
void race_result_show(void)
{
    uint16_t order[4];
    uint16_t number, other, first, place, result = 0;
    int16_t swap;

    for (number = 0; number < 4; number++)
        order[number] = number;
    for (number = 1; number < 4; number++)
        for (other = 3; other >= number; other--) {
            swap = 0;
            first = order[number - 1];
            place = order[other];
            if (finish_times[first] > finish_times[place] ||
                    (finish_times[place] == finish_times[first] &&
                    (chariots[place].distance > chariots[first].distance ||
                    (chariots[first].distance == chariots[place].distance && random_below(1) == 0))))
                swap = -1;
            if (swap) {
                order[number - 1] ^= order[other];
                order[other] ^= order[number - 1];
                order[number - 1] ^= order[other];
            }
        }
    for (number = 0; number < 4; number++)
        if (order[number] == 3)
            result = number;
    if (finish_times[3] != 0xffff) {
        message_show(race_place_texts[result]);
        switch (result) {
        case 0:
            prestige_change(10);
            reputation = add_capped(reputation, 1, 100);
            treasury += (race_odds[chariots[3].type] + 1) * race_bet;
            campaign_totals.bets_won += (int16_t)((race_odds[chariots[3].type] + 1) * race_bet);
            if (race_odds[chariots[3].type] > 1)
                race_odds[chariots[3].type]--;
            campaign_counts.races_won++;
            ceremony_play_victory(0);
            break;
        case 1:
            prestige_change(5);
            break;
        case 2:
            prestige_change(1);
            /* fall through */
        case 3:
            if (race_odds[chariots[3].type] < 5)
                race_odds[chariots[3].type]++;
            break;
        }
        rival_level += rival_level_changes[result];
        switch (difficulty[1]) {
        case 0:
            rival_level -= 3;
            break;
        case 1:
            rival_level += 3;
            break;
        case 2:
            rival_level += 6;
            break;
        }
        rival_level = rival_level > 95 ? 95 : rival_level;
        rival_level = rival_level < 75 ? 75 : rival_level;
    } else {
        message_show(race_not_finished_text);
        if (race_odds[chariots[3].type] < 5)
            race_odds[chariots[3].type]++;
    }
    if (order[0] != 3)
        provinces[chariots[order[0]].home].unrest = max(provinces[chariots[order[0]].home].unrest - 10, 1);
}

/* 4:cc16 - Make the small map: the place for the dot of a chariot at every position of the track.
 * All chariots are at the start then. Without memory for the map, the original writes it over the
 * first variables of the game. Here there is no map then, and the race goes on without the dots. */
void track_map_make(void)
{
    int16_t x, y, at;
    uint16_t count;
    int16_t number;

    track_map = heap_reserve_cleared(368, 4);
    count = 0;
    x = track_corners[0].x + 1;
    y = track_corners[0].y;
    for (number = 0; number < 72; number++)
        if (track_corners[number].x == -1) {
            track_map[count].x = -1;
            track_map[count].y = -1;
            count++;
            track_map[count].x = -1;
            track_map[count].y = -1;
            count++;
            if (number + 1 < 72) {
                x = track_corners[number + 1].x;
                y = track_corners[number + 1].y;
            }
        } else {
            if (absolute(x - track_corners[number].x) > 1) {
                if (track_corners[number].x < x)
                    for (at = x; at >= track_corners[number].x; at--) {
                        track_map[count].x = at;
                        track_map[count].y = track_corners[number].y;
                        count++;
                    }
                else
                    for (at = x; track_corners[number].x >= at; at++) {
                        track_map[count].x = at;
                        track_map[count].y = track_corners[number].y;
                        count++;
                    }
            } else if (absolute(y - track_corners[number].y) > 1) {
                if (track_corners[number].y < y)
                    for (at = y; track_corners[number].y <= at; at--) {
                        track_map[count].x = track_corners[number].x;
                        track_map[count].y = at;
                        count++;
                    }
                else
                    for (at = y; track_corners[number].y >= at; at++) {
                        track_map[count].x = track_corners[number].x;
                        track_map[count].y = at;
                        count++;
                    }
            } else {
                track_map[count].x = track_corners[number].x;
                track_map[count].y = track_corners[number].y;
                count++;
            }
            x = track_corners[number].x;
            y = track_corners[number].y;
        }
    for (number = 0; number < 4; number++)
        for (at = 0; at < 2; at++)
            ((int16_t *)&track_positions[number])[at] = 220;
}

/* 4:d0ba - A chariot race in Rome, with everything before and after it. A Tandy shows its two
 * screens in turn, so the status display has to be drawn on both. */
void chariot_race_run(void)
{
    uint16_t number;

    laps_driven = -1;
    track_marks_scatter();
    if (race_prepare()) {
        last_race_turn = turn_number;
        race_over = laps_changed = player_stamina_changed = player_wheels_changed = player_speed_changed = 0;
        sound_play(3);
        timer0_start();
        timer0_wait(18);
        keys_for_fight(FIGHT_RACE);
        while (race_over == 0) {
            timer0_start();
            drivers_decide();
            player_chariot_steer();
            chariots_take_curves();
            race_step();
            for (number = 0; number < 4; number++)
                if ((uint16_t)(stamina_changed_at[number] + 150) <= race_clock) {
                    chariots[number].stamina = add_capped(chariots[number].stamina, 1, chariot_full_stamina[chariots[number].type]);
                    stamina_changed_at[number] = race_clock;
                    if (number == 3)
                        player_stamina_changed = -1;
                }
            if (graphics_display == 6)
                race_draw_status(0);
            while (timer0_elapsed() < 7)
                ;
            if (graphics_display == 6)
                screen_flip();
            race_draw_status(-1);
        }
        keys_for_fight(FIGHT_NONE);
        race_sprites_free();
        heap_free(track_map);
        if (graphics_display == 6)
            screen_flip_end();
        sound_stop();
        sound_free(2);
        sound_free(3);
        race_result_show();
        ceremony_free();
    }
}
