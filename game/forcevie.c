#include "game.h"

/* 0:2850 - Without a mouse, the keys are explained instead of showing the menu items. */
void fleet_panel_draw(uint16_t type)
{
    fleet_menu.item_count = mouse_present ? 2 : 0;
    menu_draw(&fleet_menu, 2);
    fleet_menu.item_count = 4;
    sprite_draw(fleet_more_sprite, 90, 81);
    sprite_draw(fleet_less_sprite, 90, 91);
    text_color = COLOR_BLACK;
    text_draw(ship_offers[type].name, 124, 85);
    text_draw("Cost:", 190, 85);
    text_draw_number(ship_offers[type].price, 214, 85);
    text_draw("Available talents:", 114, 116);
    if (mouse_present == 0)
        text_draw("Enter to Buy      ESC to Cancel", 90, 105);
}

/* 0:2981 - Wait until a key chooses an item of the panel: the arrow keys more or fewer ships, Enter
 * and similar keys the purchase. */
uint16_t fleet_panel_key(Menu *menu)
{
    uint16_t item = 0x100;
    uint8_t key;

    do {
        if (arrows_held && timer0_elapsed() >= player_ticks(4)) {
            timer0_start();
            if (arrows_held & 8)
                item = 2;
            else if (arrows_held & 4)
                item = 3;
            if (arrow_repeats == 0)
                arrows_held ^= arrow_last;
        }
        if (item == 0x100) {
            key = key_poll();
            switch (key) {
            case 0:
                break;
            default:
                item = menu_item_for_key(menu, key);
                break;
            case 13:
            case 16:
            case ' ':
            case '+':
                item = 0;
                break;
            }
        }
    } while (item == 0x100);
    return item;
}

/* 0:2db0 - List the Roman fleets in a sea zone. If a list is shown already, only the title is
 * drawn. */
void fleet_list_draw(uint8_t sea_zone, char *title)
{
    uint8_t line, count;
    uint8_t number;
    int16_t y;

    cursor_push(0);
    count = fleets_in_zone(sea_zone);
    if (count) {
        if (force_list_shown == 0) {
            line = font.height + 2;
            y = 5;
            if (title)
                y = line + 5;
            if (count > 3)
                count = 3;
            force_menu.item_count = count;
            force_list_area.bottom = force_menu.area.bottom = (count + 1) * line + y + 7;
            screen_save_area(2, 0, 317, force_menu.area.bottom);
            menu_draw(&force_menu, 2);
            text_color = COLOR_BLACK;
            text_draw("Triremes  Quinqueremes  Galleons   Legion   Status", 80, y);
            y += line;
            for (number = 0; number < count; number++) {
                fleet_draw_row(zone_fleets[number], y);
                y += line;
            }
        }
        text_color = COLOR_WHITE;
        text_draw_centered(title, 160, 5);
        force_list_shown = -1;
    }
    cursor_pop();
}

/* 0:2e94 */
void fleet_draw_row(uint8_t fleet, int16_t y)
{
    uint8_t legion;
    char text[10];

    text_color = COLOR_BLACK;
    text_draw(fleet_names[fleet], 25, y);
    text_draw_number_right(fleets[fleet].ships[0], 104, y);
    text_draw_number_right(fleets[fleet].ships[1], 162, y);
    text_draw_number_right(fleets[fleet].ships[2], 216, y);
    legion = fleets[fleet].legion;
    if (legion == 0xff)
        strcpy(text, "None");
    else
        strcpy(text, roman_numeral(legions[legion].number));
    text_draw_centered(text, 256, y);
    text_draw_centered(force_status_names[fleets[fleet].status], 295, y);
}

/* 0:2f58 */
void fleet_box_draw(uint8_t fleet)
{
    force_list_area.bottom = (font.height + 6) * 2 + font.line_spacing;
    cursor_push(0);
    screen_save_area(2, 0, 317, force_list_area.bottom);
    draw_box(2, 0, 317, force_list_area.bottom, menu_color);
    text_color = COLOR_BLACK;
    text_draw("Triremes  Quinqueremes  Galleons   Legion   Status", 80, 5);
    fleet_draw_row(fleet, font.height + font.line_spacing + 5);
    cursor_pop();
}

/* 0:3cae - List the legions in a province. If a list is shown already, only its title is replaced.
 * */
void legion_list_draw(uint8_t province, char *title)
{
    uint8_t line, count;
    uint8_t number;
    int16_t y;

    cursor_push(0);
    count = legions_in_province(province);
    if (count) {
        if (force_list_shown == 0) {
            line = font.height + 2;
            y = 5;
            y = title ? line + 5 : y;
            if (count > 3)
                count = 3;
            force_menu.item_count = count;
            force_list_area.bottom = force_menu.area.bottom = (count + 1) * line + y + 7;
            screen_save_area(2, 0, 317, force_menu.area.bottom);
            menu_draw(&force_menu, 2);
            text_color = COLOR_BLACK;
            text_draw("Infantry   Cavalry     Courage      Status", 115, y);
            y += line;
            for (number = 0; number < count; number++) {
                legion_draw_row(province_legions[number], y, -1);
                y = line + y;
            }
        }
        if (title) {
            draw_color = menu_color;
            draw_filled(7, 5, 312, 15);
            text_color = COLOR_WHITE;
            text_draw_centered(title, 160, 5);
        }
        force_list_shown = -1;
    }
    cursor_pop();
}

/* 0:3db5 - The number and name, the type, the men and the status. In a list the courage is shown as
 * well, otherwise the province or the fleet where the legion is. */
void legion_draw_row(uint8_t legion, int16_t y, int16_t in_list)
{
    int16_t x;

    text_color = COLOR_BLACK;
    if (in_list)
        x = 35;
    else
        x = 25;
    text_draw_right(roman_numeral(legions[legion].number), x, y);
    x += 2;
    text_draw(legions[legion].name, x, y);
    text_draw(legion_type_names[legions[legion].type], 77, y);
    text_draw_number_right(legions[legion].infantry, 144, y);
    text_draw_number_right(legions[legion].cavalry, 188, y);
    if (in_list == 0)
        if (legions[legion].fleet == 0xff)
            text_draw_centered(area_names[legions[legion].province], 236, y);
        else
            text_draw_centered(fleet_names[legions[legion].fleet], 236, y);
    else
        text_draw_centered(courage_names[legions[legion].morale / 25], 236, y);
    text_draw_centered(force_status_names[legions[legion].status], 292, y);
}

/* 0:3ea1 */
void legion_box_draw(uint8_t legion)
{
    force_list_area.bottom = (font.height + 6) * 2 + font.line_spacing;
    cursor_push(0);
    screen_save_area(2, 0, 317, force_list_area.bottom);
    draw_box(2, 0, 317, force_list_area.bottom, menu_color);
    text_color = COLOR_BLACK;
    text_draw("Infantry   Cavalry     Courage      Status", 115, 5);
    legion_draw_row(legion, font.height + font.line_spacing + 5, -1);
    cursor_pop();
}

/* 0:3f21 */
void force_list_close(void)
{
    if (force_list_shown)
        screen_show_area(force_list_area.left, force_list_area.top, force_list_area.right, force_list_area.bottom);
    force_list_shown = 0;
}
