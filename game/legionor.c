#include "game.h"

/* 0:3ae2 - Take a legion on board of a fleet, as far as there is room. The others become recruits
 * of the province again, up to the most that it can have. Returns false if the player does not want
 * to leave them behind; then nothing changes. The caller notes which fleet has the legion. A fleet
 * always has ships. Without any, the original would divide by zero and crash. */
int16_t legion_embark(uint8_t fleet, uint8_t legion, uint8_t province)
{
    uint16_t ships = 0, left, cavalry, infantry;
    int16_t type;

    left = legion_fit_aboard(fleet, legion, &cavalry, &infantry);
    if (left) {
        int_to_text(left, file_buffer);
        strcat(file_buffer, " Legionnaires must be left behind.\nBoard the Legion?");
        if (question_ask(file_buffer) == 0)
            return 0;
    }
    legions[legion].cavalry = cavalry;
    legions[legion].infantry = infantry;
    for (type = 0; type < 3; type++)
        ships += fleets[fleet].ships[type];
    fleets[fleet].men_per_ship = (uint16_t)(cavalry * 4 + infantry) / ships;
    provinces[province].manpower = add_capped(provinces[province].manpower, left, provinces[province].manpower_full);
    return -1;
}

/* 0:3bad - Let the player choose one of the legions in an area, which can also be a sea zone. Those
 * that have acted in this turn can only be chosen with `moved_too`. A single legion is taken
 * without asking. The list stays on the screen until force_list_close. Returns NONE if no legion
 * can be chosen, or if the player gives up. The list has only the first three legions. If all of
 * them have acted and another one has not, the player can only give up. */
uint8_t legion_choose(uint8_t area, int16_t moved_too)
{
    uint8_t count, chosen = 12;
    uint16_t line = 0;

    count = legions_in_province(area);
    if (count == 0)
        return 0xff;
    if (count > 3)
        count = 3;
    force_menu.item_count = count;
    cursor_push(0);
    if (count > 1 || legions[province_legions[0]].status)
        legion_list_draw(area, province_legions_ready ? "  Select Legion  " : 0);
    if (count > 1 && (province_legions_ready || moved_too)) {
        menu_enable(&force_menu);
        while (chosen == 12) {
            line = menu_choose(&force_menu, line);
            if (line == 0xff)
                chosen = 0xff;
            else if (legions[province_legions[line]].status && moved_too == 0)
                message_show("Legion has already\nacted this turn");
            else
                chosen = province_legions[line];
        }
        menu_disable(&force_menu);
    } else {
        chosen = province_legions[0];
        if (legions[chosen].status && moved_too == 0) {
            if (count > 1)
                message_show("All legions here have\nacted this turn");
            else
                message_show("Legion has already\nacted this turn");
            chosen = 0xff;
        }
    }
    cursor_pop();
    return chosen;
}

/* 0:3f95 - Turn a legion into one of the next better type. It gets no more men, so it is not
 * complete then. */
void legion_upgrade(uint8_t legion)
{
    char text[80];

    text[0] = 0;
    strcpy(text, legions[legion].name);
    switch (legions[legion].type) {
    case 0:
        if (rank < 2)
            message_show("You cannot command a\nCavalry Legion at this rank");
        else if ((uint16_t)(legion_prices[1] - legion_prices[0]) <= (uint16_t)treasury) {
            treasury += legion_prices[0] - legion_prices[1];
            legions[legion].type = 1;
            message_show(strcat(text, " has been upgraded\nto a Cavalry Legion"));
        } else
            message_show(legion_too_dear_text);
        break;
    case 1:
        if (rank < 6)
            message_show("You cannot command a \nConsular Army at this rank");
        else if ((uint16_t)(legion_prices[2] - legion_prices[1]) <= (uint16_t)treasury) {
            treasury += legion_prices[1] - legion_prices[2];
            legions[legion].type = 2;
            message_show(strcat(text, " has been upgraded\nto a Consular Army"));
        } else
            message_show(legion_too_dear_text);
        break;
    case 2:
        message_show("Consular Armies\nmay not be upgraded");
        break;
    }
    player_talents_draw(treasury);
}

/* 0:4063 - Let the player give orders to the legions in the chosen province. Returns true if the
 * player has gone to the map with one of them, which ends the visit to the province. */
int16_t legion_orders_give(void)
{
    int16_t done = 0;
    uint16_t item, type;

    type = item = 0;
    cursor_push(0);
    legion_orders_draw();
    while (done == 0) {
        item = menu_choose(&legion_menu, item);
        switch (item) {
        case 0:
            click_end();
            if (legion_total == 12)
                message_show("All legions have been raised");
            else if (rank_legions[rank] <= legion_total)
                message_show("You cannot command any more\nlegions at this rank");
            else {
                int16_t raised;

                menu_draw(&legion_type_menu, 1);
                raised = 0;
                while (raised == 0) {
                    type = menu_choose(&legion_type_menu, type);
                    switch (type) {
                    case 2:
                        if (rank < 6) {
                            message_show("You cannot command a \nConsular Army at this rank");
                            break;
                        }
                        /* fall through */
                    case 1:
                        if (rank < 2) {
                            message_show("You cannot command a\nCavalry Legion at this rank");
                            break;
                        }
                        /* fall through */
                    case 0:
                        if (legion_raise(chosen_area, type) == 0)
                            break;
                        /* fall through */
                    default:
                        raised = -1;
                        break;
                    }
                    menu_draw_item(&legion_type_menu, type, 0);
                }
                force_list_close();
                legion_orders_draw();
            }
            break;
        case 1: {
            uint8_t legion;

            menu_disable(&legion_menu);
            legion = legion_choose(chosen_area, 0);
            if (legion < 12) {
                legion_reinforce(chosen_area, legion);
                force_list_close();
            }
            legion_list_draw(chosen_area, legion_list_text);
            menu_enable(&legion_menu);
            break;
        }
        case 2: {
            uint8_t legion;

            menu_disable(&legion_menu);
            legion = legion_choose(chosen_area, 0);
            menu_enable(&legion_menu);
            if (legion < 12) {
                force_list_close();
                map_show(chosen_area);
                legion_box_draw(legion);
                cursor_show();
                legion_march(legion);
                cursor_pop();
                return -1;
            }
            legion_list_draw(chosen_area, legion_list_text);
            break;
        }
        case 3: {
            uint8_t legion;

            menu_disable(&legion_menu);
            legion = legion_choose(chosen_area, -1);
            if (legion < 12) {
                legion_upgrade(legion);
                force_list_close();
            }
            legion_list_draw(chosen_area, legion_list_text);
            menu_enable(&legion_menu);
            break;
        }
        case 4:
            force_list_close();
            legion_list_show();
            legion_list_draw(chosen_area, legion_list_text);
            break;
        case 5:
        case 0xff:
            force_list_close();
            done = -1;
            break;
        }
        menu_draw_item(&legion_menu, item, 0);
    }
    cursor_pop();
    return 0;
}

/* 0:427e - Show the list of all legions until the player clicks or presses a key. */
void legion_list_show(void)
{
    uint8_t legion;
    int16_t height, top, bottom, y;
    char text[60];

    cursor_push(0);
    legions_in_province(chosen_area);
    if (legion_total) {
        height = (uint8_t)((legion_total + 3) * font.height + font.line_spacing + 12);
        top = (200 - height) / 2;
        bottom = height + top;
        y = font.line_spacing + top + 5;
        screen_save_area(2, top, 317, bottom);
        draw_box(2, top, 317, bottom, menu_color);
        strcpy(text, "Complete Legion List -- ");
        strcat(text, continue_text);
        text_color = COLOR_WHITE;
        text_draw_centered(text, 160, top + 5);
        text_color = COLOR_BLACK;
        text_draw("Infantry   Cavalry     Location      Status", 115, (font.height + 3) * 2 + top);
        y += font.height * 2;
        for (legion = 0; legion < 12; legion++)
            if (legions[legion].type != 0xff)
                legion_draw_row(legion, y += font.height, 0);
        confirm_wait();
        screen_show_area(2, top, 317, bottom);
    }
    cursor_pop();
}

/* 0:4390 - Raise a legion in a province. It is smaller than usual if there are not enough recruits.
 * Returns false if there are hardly any, or if the player cannot pay for it. The price is the same
 * for a small one, and it would even be paid with 12 legions already. The caller has to look at
 * that first. */
int16_t legion_raise(uint8_t province, uint16_t type)
{
    int16_t raised = 0, men, cavalry, infantry, slot;

    men = provinces[province].manpower;
    if (men < 100) {
        message_show("There are not enough\nrecruits to raise a legion");
        return 0;
    }
    if (legion_prices[type] <= (uint16_t)treasury) {
        slot = legion_infantry_full[type];
        cavalry = legion_cavalry_full[type];
        infantry = slot;
        if (infantry + cavalry > men) {
            if (cavalry > men) {
                cavalry = men;
                infantry = 0;
            } else
                infantry = men - cavalry;
        }
        for (slot = 0; slot < 12; slot++)
            if (legions[slot].type == 0xff) {
                legions[slot].type = type;
                legions[slot].infantry = infantry;
                legions[slot].cavalry = cavalry;
                legions[slot].morale = provinces[province].morale;
                legions[slot].province = province;
                legions[slot].status = 2;
                legions[slot].met_elephants = 0;
                legions[slot].home_province = province;
                legions[slot].fleet = 0xff;
                strcpy(legions[slot].name, province_short_names[province]);
                provinces[province].legions_raised++;
                if (provinces[province].legions_raised > 50)
                    provinces[province].legions_raised = 1;
                legions[slot].number = provinces[province].legions_raised;
                provinces[province].manpower -= infantry + cavalry;
                legion_appoint_commander(slot);
                break;
            }
        treasury -= legion_prices[type];
        raised = -1;
    } else
        message_show(legion_too_dear_text);
    player_talents_draw(treasury);
    province_manpower_draw(provinces[province].manpower);
    return raised;
}

/* 0:4539 - Fill a legion up with recruits of a province. The player pays the share of a whole
 * legion's price that belongs to the new men; if there is not enough money, fewer of them join. At
 * most a quarter of the province's recruits can ride. The morale becomes the average of the old and
 * the new men, and the legion cannot do anything else in this turn. If a legion without any men
 * gets none, the original divides by zero and crashes. Here nothing happens then. */
void legion_reinforce(uint8_t province, uint8_t legion)
{
    uint8_t type;
    uint16_t old, full, cavalry, infantry, affordable, recruits, added;

    infantry = cavalry = 0;
    type = legions[legion].type;
    full = legion_cavalry_full[type] + legion_infantry_full[type];
    if (legion_infantry_full[type] == legions[legion].infantry && legions[legion].cavalry == legion_cavalry_full[type]) {
        message_show("Legion is already\nat full strength");
        return;
    }
    old = legions[legion].infantry + legions[legion].cavalry;
    if (legion_prices[type] > treasury)
        affordable = (uint32_t)treasury * full / legion_prices[type];
    else
        affordable = provinces[province].manpower;
    recruits = provinces[province].manpower;
    recruits = recruits > affordable ? affordable : recruits;
    if (legions[legion].cavalry < legion_cavalry_full[type])
        if ((uint16_t)(legion_cavalry_full[type] - legions[legion].cavalry) < (cavalry = min(provinces[province].manpower / 4, recruits)))
            cavalry = legion_cavalry_full[type] - legions[legion].cavalry;
    recruits -= cavalry;
    if (legions[legion].infantry < legion_infantry_full[type])
        if ((uint16_t)(legion_infantry_full[type] - legions[legion].infantry) < (infantry = recruits))
            infantry = legion_infantry_full[type] - legions[legion].infantry;
    legions[legion].cavalry += cavalry;
    legions[legion].infantry += infantry;
    added = infantry + cavalry;
    provinces[province].manpower -= added;
    legions[legion].morale = (provinces[province].morale * (uint32_t)added + (uint32_t)legions[legion].morale * old) / (uint16_t)(added + old);
    treasury -= legion_prices[type] * (uint32_t)added / full;
    if (added)
        legions[legion].status = 2;
    player_talents_draw(treasury);
    province_manpower_draw(provinces[province].manpower);
}

/* 0:470e - Show the menu for the legions in the chosen province, and a list of them. */
void legion_orders_draw(void)
{
    cursor_push(0);
    click_end();
    menu_draw(&legion_menu, 1);
    legion_list_draw(chosen_area, legion_list_text);
    cursor_pop();
}

/* 0:4731 - Give a legion a commander at random and say who it is. If nobody is left, those who have
 * died are available again. There are more commanders than legions, so there is always one.
 * Otherwise the original would use whatever number is left in memory; here it would be the first
 * commander. */
void legion_appoint_commander(uint16_t legion)
{
    uint8_t number, available[24];
    uint16_t count = 0, commander;

    if (legions[legion].type != 0xff) {
        number = 0;
        do {
            if (commanders[number].status == 1)
                available[count++] = number;
            number++;
        } while (number < 24);
        if (count == 0)
            for (number = 0; number < 24; number++)
                if (commanders[number].status) {
                    commanders[number].status = 1;
                    available[count++] = number;
                }
        commander = available[random_below(count)];
        legions[legion].commander = commander;
        commanders[commander].status = 0;
        strcpy(file_buffer, text_at(commanders[commander].name));
        strcat(file_buffer, " is assigned\nto command ");
        strcat(file_buffer, roman_numeral(legions[legion].number));
        strcat(file_buffer, legions[legion].name);
        message_show(file_buffer);
    }
}
