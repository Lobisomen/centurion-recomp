#include "game.h"

/* 0:2456 - Let the player buy ships in a province, for the first Roman fleet off its coast or else
 * for a new one. A fleet that gets ships cannot act before the next turn. A fleet that was lost
 * because it had nowhere to retreat still has its ships in its record. The next new fleet in its
 * place gets them without paying, even if the player buys nothing. */
void fleet_build(uint8_t province)
{
    uint8_t number, found = 0xff, count, fleet;
    uint16_t galleys, quinqueremes, third;
    uint16_t total, item;
    int16_t done;

    done = item = total = 0;
    click_end();
    for (number = count = 0; number < 3; number++)
        if (fleets[number].status != 0xff)
            count++;
    for (fleet = 0; fleet < 3; fleet++)
        if (map_links[province][0] == fleets[fleet].sea_zone && fleets[fleet].status != 0xff) {
            found = fleet;
            break;
        }
    if (found == 0xff)
        for (fleet = 0; fleet < 3; fleet++)
            if (fleets[fleet].status == 0xff)
                break;
    if (province_sea_zone(province) == 0xff)
        message_show("There is no ocean here");
    else if (rank_fleets[rank] == 0)
        message_show("You cannot command any\nfleets at this rank");
    else if (foreign_fleet_off_coast(province))
        message_show("The enemy fleet\nprevents any shipbuilding");
    else if (count == 3 && found == 0xff)
        message_show("All fleets have been built");
    else if (rank_fleets[rank] <= count && found == 0xff)
        message_show("You cannot command any more\nfleets at this rank");
    else {
        cursor_push(0);
        fleet_ships_draw(fleet);
        galleys = fleets[fleet].ships[0];
        quinqueremes = fleets[fleet].ships[1];
        third = fleets[fleet].ships[2];
        number = 0;
        do {
            ships_ordered[number] = 0;
            number++;
        } while (number < 3);
        while (done == 0) {
            item = menu_choose(&ship_type_menu, item);
            menu_disable(&ship_type_menu);
            switch (item) {
            case 0:
                fleet_order_ships(fleet, item, galleys);
                break;
            case 1:
                fleet_order_ships(fleet, item, quinqueremes);
                break;
            case 2:
                fleet_order_ships(fleet, item, third);
                break;
            case 3:
            case 0xff:
                done = -1;
                break;
            }
            menu_draw_item(&ship_type_menu, item, 0);
            menu_enable(&ship_type_menu);
        }
        for (number = 0; number < 3; number++)
            total += fleets[fleet].ships[number];
        if (found == 0xff) {
            if (total) {
                fleets[fleet].status = 2;
                fleets[fleet].legion = 0xff;
                fleets[fleet].home_province = province;
                fleets[fleet].sea_zone = province_sea_zone(province);
            }
        } else if ((uint16_t)(third + quinqueremes + galleys) < total)
            fleets[fleet].status = 2;
        cursor_pop();
    }
}

/* 0:26ce - Let the player change the order for one type of ship. Ships from this visit can be given
 * back at the full price, but not the ones that the fleet had before it. Nothing is paid until the
 * player buys. */
void fleet_order_ships(uint16_t fleet, uint16_t type, uint16_t ships_before)
{
    uint16_t talents, ships;
    int16_t done, change;

    done = change = 0;
    screen_save_area(84, 75, 234, 131);
    fleet_panel_draw(type);
    ships = fleets[fleet].ships[type];
    talents = treasury;
    click_end();
    while (done == 0) {
        draw_color = COLOR_WHITE;
        draw_filled(101, 84, 119, 95);
        text_color = COLOR_BLACK;
        text_draw_number_right(ships_ordered[type] + change, 119, 85);
        draw_color = menu_color;
        draw_filled(194, 116, 229, 126);
        text_color = COLOR_BLACK;
        text_draw_number(talents, 194, 116);
        switch (fleet_panel_choose(&fleet_menu)) {
        case 0:
            if (change > 0) {
                ships_ordered[type] += change;
                fleets[fleet].ships[type] += change;
            } else if (change < 0) {
                change = absolute(change);
                ships_ordered[type] -= change;
                fleets[fleet].ships[type] -= change;
            }
            treasury = talents;
            /* falls through */
        case 1:
        case 0xff:
            done = -1;
            break;
        case 2:
            if (ships < 999 && ship_offers[type].price <= talents) {
                ships++;
                change++;
                talents -= ship_offers[type].price;
            }
            break;
        case 3:
            if (ships > ships_before) {
                ships--;
                change--;
                talents += ship_offers[type].price;
            }
            break;
        }
    }
    screen_show_area(84, 75, 234, 131);
    player_talents_draw(treasury);
    fleet_ships_draw(fleet);
}

/* 0:28fe - Let the player choose an item of the window. A click counts at once. While the button
 * stays down, the item below the pointer is chosen again about seven times a second, so that the
 * number of ships goes on changing. Returns the number of the item, or MENU_CANCELLED. */
uint16_t fleet_panel_choose(Menu *menu)
{
    uint16_t item = 0x100;

    if (mouse_present) {
        cursor_push(1);
        while (item == 0x100) {
            mouse_poll();
            cursor_move(mouse_position.x, mouse_position.y);
            if (mouse_button == 0)
                fleet_button_was_up = -1;
            if (fleet_button_was_up || timer0_elapsed() >= player_ticks(10)) {
                if (mouse_button) {
                    fleet_button_was_up = 0;
                    item = menu_item_at(menu, &mouse_position);
                } else
                    item = menu_item_for_key(menu, key_poll());
                timer0_start();
            }
        }
        cursor_pop();
        return item;
    }
    return fleet_panel_key(menu);
}

/* 0:2a30 - Show the menu with the types of ships, how many of each a fleet has, and its name. */
void fleet_ships_draw(int16_t fleet)
{
    uint16_t type;
    char *space;

    cursor_push(0);
    click_end();
    for (type = 0; type < 3; type++) {
        int_to_text(fleets[fleet].ships[type], file_buffer);
        space = strchr(ship_type_items[type].text, ' ');
        if (space) {
            space[1] = 0;
            strcat(ship_type_items[type].text, file_buffer);
            strcat(ship_type_items[type].text, " ships");
        }
    }
    menu_draw(&ship_type_menu, 1);
    sprite_draw(ship_type_sprites[0], 90, 96);
    sprite_draw(ship_type_sprites[1], 82, 121);
    sprite_draw(ship_type_sprites[2], 65, 150);
    text_color = COLOR_BLACK;
    text_draw_centered(fleet_names[fleet], 109, 183);
    cursor_pop();
}

/* 0:2c6d - Let the player choose one of the Roman fleets in a sea zone that can still act this
 * turn. If it is the only fleet there, it is taken at once. Otherwise a list appears, which stays
 * on the screen until force_list_close. Returns NONE if no fleet can act, or if the player gives
 * up. */
uint8_t fleet_choose(uint8_t sea_zone)
{
    uint8_t count, chosen = 3;
    uint16_t line = 0;

    count = fleets_in_zone(sea_zone);
    if (count == 0)
        return 0xff;
    if (count > 3)
        count = 3;
    force_menu.item_count = count;
    cursor_push(0);
    if (count > 1 || fleets[zone_fleets[0]].status != 0)
        fleet_list_draw(sea_zone, zone_fleets_ready ? "Select Fleet" : 0);
    if (count > 1 && zone_fleets_ready) {
        menu_enable(&force_menu);
        while (chosen == 3) {
            line = menu_choose(&force_menu, line);
            if (line == 0xff)
                chosen = 0xff;
            else if (fleets[zone_fleets[line]].status == 0)
                chosen = zone_fleets[line];
            else
                message_show("Fleet has already\nacted this turn");
        }
        menu_disable(&force_menu);
    } else {
        chosen = zone_fleets[0];
        if (fleets[chosen].status != 0) {
            if (count > 1)
                message_show("All fleets here have\nacted this turn");
            else
                message_show("Fleet has already\nacted this turn");
            chosen = 0xff;
        }
    }
    cursor_pop();
    return chosen;
}

/* 0:2fd4 - Show the list of all Roman fleets until the player clicks or presses a key. */
void fleet_list_show(void)
{
    uint8_t number, height;
    int16_t top, bottom, y;
    char title[60];

    cursor_push(0);
    fleets_in_zone(chosen_area);
    if (roman_fleet_total) {
        height = (roman_fleet_total + 3) * font.height + font.line_spacing + 12;
        top = (200 - height) / 2;
        bottom = height + top;
        y = font.line_spacing + top + 5;
        screen_save_area(2, top, 317, bottom);
        draw_box(2, top, 317, bottom, menu_color);
        strcpy(title, "Complete Fleet List -- ");
        strcat(title, continue_text);
        text_color = COLOR_WHITE;
        text_draw_centered(title, 160, top + 5);
        text_color = COLOR_BLACK;
        text_draw("Triremes  Quinqueremes  Galleons   Legion   Status", 80, (font.height + 3) * 2 + top);
        y += font.height * 2;
        for (number = 0; number < 3; number++)
            if (fleets[number].status != 0xff)
                fleet_draw_row(number, y += font.height);
        confirm_wait();
        screen_show_area(2, top, 317, bottom);
    }
    cursor_pop();
}
