#include "game.h"

/* 0:5fa6 - A legion meets the leader of a free province. In the end the player leaves, or there is
 * a battle, or the province becomes an ally. Returns whether it belongs to Rome then. Original
 * quirk: a victory does not change `agreed_level`. If Rome loses an ally and then conquers it, the
 * old agreement still counts: more tribute than that costs reputation every turn. With bugs_are_fixed,
 * a conquered province has no agreement, like all of them at the start. */
int16_t talks_hold(uint8_t province, uint8_t legion)
{
    ArchiveItem texts;
    uint8_t answers[3];
    uint8_t *answer_list, *reactions;
    uint8_t topic, trust, columns, shift, answer, kind;
    uint16_t item;
    int16_t done, joined;

    click_end();
    if (provinces[province].was_lost) {
        strcpy(file_buffer, roman_numeral(legions[legion].number));
        rebel_words[0] = legions[legion].name;
        rebel_words[2] = area_names[province];
        for (item = 0; item < 4; item++)
            strcat(file_buffer, rebel_words[item]);
        message_show(file_buffer);
        program_disk_wait();
        joined = land_battle_run(province, legion, 0xff);
        if (joined) {
            provinces[province].status = 1;
            provinces[province].status_turns = 0;
            provinces[province].tribute_level = usual_tribute;
            if (bugs_are_fixed())
                provinces[province].agreed_level = TRIBUTE_LEVEL_MOST;
            fleets_disband_foreign(province);
        }
        return joined;
    }
    cursor_push(0);
    if (talks_show(province, &texts) == 0) {
        cursor_pop();
        return 0;
    }
    done = joined = 0;
    shift = topic = 0;
    trust = reputation / 34;
    reactions = (uint8_t *)text_at(talk_reactions[province]);
    answer_list = (uint8_t *)text_at(talk_answers[province]);
    columns = talk_reaction_columns[province];
    if (provinces[province].unrest > 75 && trust)
        trust--;
    if ((uint16_t)(legions[legion].infantry + legions[legion].cavalry) < (uint16_t)(provinces[province].infantry + provinces[province].cavalry))
        shift = columns;
    if (talk_rank_needed[province] <= rank && talk_reputation_needed[province] <= reputation)
        topic = 1;
    while (done == 0) {
        text_table_copy(file_buffer, topic, &texts);
        story_print(text_pick_variant(file_buffer), 15, '"');
        talk_menu.item_count = 3;
        for (item = 0; item < 3; item++) {
            answers[item] = answer = answer_list[topic * 3 + item];
            if (answer == 61)
                talk_menu.item_count = 2;
            talk_items[item].text = answer_kind_names[answer_kinds[answer]];
            talk_items[item].hotkey = answer_kind_keys[answer_kinds[answer]];
        }
        draw_to_hidden_screen();
        draw_color = menu_color;
        draw_filled(10, 151, 103, 197);
        for (item = 0; item < 4; item++)
            sprite_draw(talk_window_sprites + item + 4, talk_menu.left, talk_menu.top);
        menu_draw(&talk_menu, 0);
        draw_to_visible_screen();
        screen_show_area(8, 151, 110, 198);
        for (item = 0; (item = menu_choose(&talk_menu, item)) == 0xff; item = 0)
            ;
        answer = answers[item];
        kind = answer_kinds[answer];
        story_print(answer_texts[answer], 9, '"');
        if (kind > 1) {
            pause_wait(72);
            topic = kind >= 14 ? ((uint8_t)(kind - 14) < talk_tribute_limit[province] ? 2 : 3) : reactions[columns * trust * 2 + (uint8_t)(answer_columns[answer] + shift)];
            if (topic == 2) {
                provinces[province].agreed_level = provinces[province].tribute_level = item + 1;
                provinces[province].status = 2;
                campaign_counts.alliances++;
                provinces[province].status_turns = 0;
                provinces[province].manpower += provinces[province].cavalry;
                provinces[province].manpower += provinces[province].infantry;
                if (provinces[province].manpower_full < provinces[province].manpower)
                    provinces[province].manpower = provinces[province].manpower_full;
                text_table_copy(file_buffer, topic, &texts);
                story_print(text_pick_variant(file_buffer), 15, '"');
                if (province != 2) {
                    story_skip_lines(1);
                    story_wait();
                    archive_item_free(&texts);
                    joined = done = -1;
                } else {
                    story_skip_lines(1);
                    story_wait();
                    sound_play(8);
                    sprite_draw(queen_sprites + 2, 0, 0);
                    draw_color = view_color;
                    draw_filled(8, 151, 107, 198);
                    story_print("Cleopatra entertains the Romans in her palace, and the celebration lasts five days.", 0, 0);
                    story_skip_lines(1);
                    story_print("Infatuated with the Aegyptian queen, you tarry in Alexandria until finally you gain entrance to her bedchamber on her barge. Cleopatra is as sharp-tongued as ever.", 0, 0);
                    story_skip_lines(1);
                    story_wait();
                    sprite_draw(queen_sprites + 1, 0, 0);
                    sprite_draw(queen_sprites, 8, 79);
                    topic = 15;
                }
            }
            if (province == 2) {
                switch (topic) {
                case 17:
                case 18:
                case 19:
                    text_table_copy(file_buffer, topic, &texts);
                    story_print(text_pick_variant(file_buffer), 15, '"');
                    story_skip_lines(1);
                    pause_wait(144);
                    story_print("Cleopatra calls the guards, and you quickly turn to leave, wishing to avoid the humiliation of being escorted to the door.  The audience has not turned out very well, but the alliance remains intact.", 0, 0);
                    story_wait();
                    break;
                case 21:
                    story_skip_lines(2);
                    draw_color = view_color;
                    draw_filled(8, 151, 107, 198);
                    palace_play();
                    pause_wait(144);
                    draw_color = view_color;
                    draw_filled(8, 79, 105, 146);
                    sprite_draw(queen_sprites + 2, 0, 0);
                    text_color = COLOR_RED;
                    text_draw_centered(continue_text, 212, 184);
                    screen_save_area(0, 0, 319, 199);
                    mouse_poll();
                    palace_lightning();
                    while (mouse_button == 0) {
                        if (key_poll())
                            break;
                        mouse_poll();
                        if (timer0_elapsed() > 72) {
                            timer0_start();
                            if (random_below(12) < 2)
                                palace_lightning();
                        }
                    }
                    screen_flip_end();
                    break;
                case 22:
                    break;
                default:
                    continue;
                }
                archive_item_free(&texts);
                sprites_free(palace_sprites);
                sprites_free(queen_sprites);
                joined = done = -1;
                sound_stop();
                sound_free(8);
            }
        } else {
            archive_item_free(&texts);
            if (province == 2) {
                sprites_free(palace_sprites);
                sprites_free(queen_sprites);
            }
            done = -1;
            if (kind == 0)
                pause_wait(72);
            else {
                program_disk_wait();
                joined = land_battle_run(province, legion, 0xff);
                if (joined) {
                    provinces[province].status = 1;
                    provinces[province].status_turns = 0;
                    provinces[province].tribute_level = usual_tribute;
                    if (bugs_are_fixed())
                        provinces[province].agreed_level = TRIBUTE_LEVEL_MOST;
                }
            }
        }
    }
    if (joined)
        fleets_disband_foreign(province);
    cursor_pop();
    sprites_free(talk_window_sprites);
    return joined;
}
