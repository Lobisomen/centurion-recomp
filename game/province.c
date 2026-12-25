#include "game.h"

/* 0:69f0 - Show the list. If it is too long for one page, the rest follows on a second one. */
void province_list_show(void)
{
    uint8_t number = 0, lines;
    uint16_t place, drawn, next;
    int16_t line_height, height, top, bottom, y, more;

    line_height = font.height + font.line_spacing;
    more = 0;
    for (place = 0; place < 27; place++)
        if (provinces[place].status >= 1)
            number++;
    if (number) {
        lines = number;
        if (lines > 14) {
            lines = 14;
            more = -1;
        }
        height = lines * font.height + (line_height + 4) * 3;
        top = 90 - height / 2;
        bottom = height + top;
        cursor_push(0);
        screen_save_area(24, top, 295, bottom);
        draw_box(24, top, 295, bottom, menu_color);
        text_color = COLOR_WHITE;
        text_draw_centered("Province List", 160, top + 6);
        text_draw_centered(continue_text, 160, bottom -= line_height + 2);
        text_color = COLOR_BLACK;
        for (place = 0; place < 4; place++)
            text_draw(province_list_headings[place].text, province_list_headings[place].x, line_height + top + 6);
        y = (line_height + 3) * 2 + top;
        for (place = drawn = 0; place < 27; place++) {
            number = province_list_order[place];
            if (provinces[number].status >= 1) {
                province_draw_row(number, y);
                y += font.height;
                if (lines <= ++drawn)
                    break;
            }
        }
        confirm_wait();
        next = ++place;
        y = (line_height + 3) * 2 + top;
        if (more) {
            draw_color = menu_color;
            draw_filled(30, y, 289, bottom);
            for (place = next; place < 27; place++) {
                number = province_list_order[place];
                if (provinces[number].status >= 1) {
                    province_draw_row(number, y);
                    y += font.height;
                }
            }
            confirm_wait();
        }
        screen_show_area(24, top, 295, bottom + line_height + 2);
        cursor_pop();
    }
}

/* 0:6cdc - The same as rome_orders_give for another province. */
void province_orders_give(uint8_t province)
{
    uint8_t talents;
    uint16_t item, legion;
    int16_t covered = -1, done, found;
    char number[6];

    click_end();
    item = 0;
    cursor_push(0);
    landscape_show(province);
    draw_color = view_color;
    found = done = 0;
    draw_filled(0, 65, 319, 199);
    text_color = COLOR_BLACK;
    text_draw_centered(area_names[province], 160, 65);
    player_status_draw();
    province_status_draw(province);
    draw_to_visible_screen();
    screen_show_area(0, 0, 319, 199);
    while (done == 0) {
        if (covered) {
            province_menu.items[4].disabled = province_sea_zone(province) == 0xff ? 0xff : 0;
            menu_draw(&province_menu, 1);
            covered = 0;
        }
        item = menu_choose(&province_menu, item);
        switch (item) {
        case 0:
            done = legion_orders_give();
            covered = -1;
            break;
        case 1:
            for (legion = 0; legion < 12; legion++)
                if (legions[legion].type != 0xff && legions[legion].province == province) {
                    menu_disable(&province_menu);
                    if (question_ask("Are you sure?")) {
                        if (provinces[province].status == 1) {
                            reputation >>= 1;
                            provinces[province].unrest = provinces[province].unrest > 50 ? 50 : provinces[province].unrest;
                            provinces[province].unrest <<= 1;
                        } else {
                            reputation >>= 2;
                            provinces[province].unrest = provinces[province].unrest > 25 ? 25 : provinces[province].unrest;
                            provinces[province].unrest <<= 2;
                        }
                        talents = provinces[province].wealth;
                        treasury += talents;
                        campaign_totals.plunder += talents;
                        if (talents == 0)
                            message_show("There's nothing\nto plunder");
                        else {
                            provinces[province].income >>= 1;
                            provinces[province].wealth = 0;
                            strcpy(file_buffer, "You plunder the province for ");
                            strcat(file_buffer, int_to_text(talents, number));
                            strcat(file_buffer, "\ntalents.  The natives are upset.");
                            message_show(file_buffer);
                        }
                        player_status_draw();
                        province_status_draw(province);
                    }
                    menu_enable(&province_menu);
                    found = -1;
                    break;
                }
            if (found == 0)
                message_show("You must have a legion\nthere to plunder");
            menu_draw_item(&province_menu, 1, 0);
            break;
        case 2:
            tribute_choose(province);
            covered = -1;
            break;
        case 3:
            province_games_choose(province);
            covered = -1;
            break;
        case 4:
            fleet_build(province);
            covered = -1;
            break;
        case 5:
            province_list_show();
            menu_draw_item(&province_menu, 5, 0);
            break;
        case 6:
        case 0xff:
            done = -1;
            break;
        }
    }
    map_show(province);
    cursor_pop();
}

/* 0:722f - Show the name of an area that is not Roman, and whose army or fleet is there. */
void foreign_area_show(uint8_t area)
{
    int16_t number;
    int16_t found;

    file_buffer[0] = 0;
    for (found = number = 0; number < 11; number++)
        if (invaders[number].army.active && invaders[number].area == area) {
            strcpy(file_buffer, "Marauding Army\nof ");
            strcat(file_buffer, area_names[invaders[number].army.nation]);
            strcat(file_buffer, "\nin ");
            found = -1;
            break;
        }
    if (found == 0 && area > 26)
        for (number = 3; number < 6; number++)
            if (fleets[number].status != 0xff && fleets[number].sea_zone == area) {
                strcpy(file_buffer, fleet_names[number]);
                strcat(file_buffer, "\nin ");
                break;
            }
    strcat(file_buffer, area_names[area]);
    message_show(file_buffer);
}

/* 0:738a - Show Rome, and let the player give orders there. That ends when the player goes back to
 * the map or marches away with a legion. */
void rome_orders_give(void)
{
    int16_t done = 0, covered = -1;
    uint16_t item;

    item = 0;
    cursor_push(0);
    click_end();
    rome_draw();
    while (done == 0) {
        if (covered)
            menu_draw(&rome_menu, 1);
        covered = -1;
        item = menu_choose(&rome_menu, item);
        switch (item) {
        case 0:
            done = legion_orders_give();
            break;
        case 1:
            tribute_choose(0);
            break;
        case 2:
            if (rome_games_choose())
                rome_draw();
            break;
        case 3:
            fleet_build(0);
            break;
        case 4:
            tribute_policy_choose();
            break;
        case 5:
            province_list_show();
            break;
        case 6:
        case 0xff:
            done = -1;
            covered = 0;
            break;
        }
    }
    map_show(0);
    cursor_pop();
}

/* 0:7d0c - Choose the tribute of one province. */
void tribute_choose(uint8_t province)
{
    uint16_t level = provinces[province].tribute_level;

    click_end();
    help_set_province(province);
    cursor_push(0);
    menu_draw(&tribute_menu, 1);
    if (mouse_present)
        menu_draw_item(&tribute_menu, level, -1);
    level = menu_choose(&tribute_menu, level);
    if (level < 5)
        provinces[province].tribute_level = level;
    cursor_pop();
}

/* 0:7d6e - Choose the same tribute for all provinces, also for those that are won later. */
void tribute_policy_choose(void)
{
    uint16_t level, province;

    level = usual_tribute;
    click_end();
    help_set_province(ALL_PROVINCES);
    cursor_push(0);
    menu_draw(&tribute_policy_menu, 1);
    text_color = COLOR_BLACK;
    if (mouse_present)
        menu_draw_item(&tribute_policy_menu, level, -1);
    level = menu_choose(&tribute_policy_menu, level);
    if (level < 5) {
        usual_tribute = level;
        for (province = 0; province < 27; province++)
            if (provinces[province].status)
                provinces[province].tribute_level = usual_tribute;
    }
    cursor_pop();
}
