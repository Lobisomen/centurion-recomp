#include "game.h"

/* 0:079e - Play until the player leaves the game, has won it or has lost the last province. */
void game_run(int16_t count, char *words[])
{
    int16_t over = 0, exists;
    bool turn_is_new;
    uint8_t button, area, fleet, legion;
    uint16_t number;

    clock_read();
    display_detect();
    options_read(count, words);
    tandy_more_pages = 0xff;
    graphics_start();
    drives_detect();
    if (game_prepare() == 0)
        game_quit(1);
    draw_color = COLOR_BLACK;
    draw_filled(0, 0, 319, 199);
    map_show(0);
    cursor_show();
    while (over == 0) {
        turn_is_new = false;
        button = click_wait();
        if (button) {
            if (rect_contains(mouse_position.x, mouse_position.y, &end_turn_button)) {
                turn_end();
                turn_is_new = true;
            } else if (rect_contains(mouse_position.x, mouse_position.y, &year_box)) {
                sound_stop();
                over = game_menu_choose();
                map_show(0xff);
            } else {
                area = map_area_at(mouse_position.x, mouse_position.y);
                if (area < 27) {
                    if (provinces[area].status) {
                        chosen_area = area;
                        if (button == 1) {
                            sound_stop();
                            if (area == 0)
                                rome_orders_give();
                            else
                                province_orders_give(area);
                        } else if (button == 2) {
                            legion = legion_choose(area, 0);
                            force_list_close();
                            if (legion < 12) {
                                legion_box_draw(legion);
                                legion_march(legion);
                            }
                        }
                    } else
                        foreign_area_show(area);
                } else if (area != 0xff) {
                    fleet = 0xff;
                    for (number = 0; number < 6; number++)
                        if (fleets[number].sea_zone == area && fleets[number].status != 0xff)
                            fleet = number;
                    if (fleet == 0xff)
                        foreign_area_show(area);
                    else if (button == 1) {
                        if (fleet < 3) {
                            fleet = fleet_choose(area);
                            force_list_close();
                            if (fleet < 3) {
                                fleet_box_draw(fleet);
                                fleet_sail(fleet);
                            }
                        } else
                            foreign_area_show(area);
                    } else if (button == 2) {
                        legion = legion_choose(area, 0);
                        force_list_close();
                        if (legion < 12) {
                            legion_box_draw(legion);
                            legion_march(legion);
                        }
                    }
                }
            }
        } else
            switch ((uint8_t)to_upper(last_key)) {
            case 27:
                sound_stop();
                over = game_menu_choose();
                map_show(0xff);
                break;
            case 'E':
                turn_end();
                turn_is_new = true;
                break;
            case 'F':
                fleet_list_show();
                break;
            case 'L':
                legion_list_show();
                break;
            case 'M':
                map_show(0xff);
                break;
            case 'P':
                province_list_show();
                break;
            case 'Q':
                if (question_ask("Really Quit?"))
                    over = -1;
                break;
            }
        exists = 0;
        for (number = 0; number < 27; number++)
            if (provinces[number].status)
                exists = -1;
        if (exists == 0) {
            message_show("Sic Transit Gloria Mundi\nThe Roman Empire Has Fallen");
            over = -1;
        }
        click_end();
        if (rank == 8) {
            over = -1;
            program_disk_wait();
            ending_show();
        }
        if (turn_is_new && over == 0)
            autosave_write();
    }
    game_quit(0);
}
