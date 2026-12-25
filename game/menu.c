#include "game.h"

/* 0:54ec - Let the player choose an item with the mouse or by key. Returns its number, or
 * MENU_CANCELLED. Without a mouse, `item` is the one selected at first. */
uint16_t menu_choose(Menu *menu, uint16_t item)
{
    uint16_t chosen = 0x100;

    if (mouse_present) {
        cursor_push(1);
        click_end();
        help_open(menu);
        while (chosen == 0x100)
            if (click_wait() == 1)
                chosen = menu_item_at(menu, &mouse_position);
            else
                chosen = menu_item_for_key(menu, last_key);
        help_close();
        menu_draw_item(menu, chosen, -1);
        click_end();
        cursor_pop();
        return chosen;
    }
    return menu_choose_by_key(menu, item);
}

/* 0:554f - Number of the menu item under a point, or NO_MENU_ITEM. */
uint16_t menu_item_at(Menu *menu, Point *point)
{
    Point place;
    uint8_t item;

    place = *point;
    if (rect_contains(place.x, place.y, (Rect *)menu)) {
        place.x -= menu->area.left;
        place.y -= menu->area.top;
        for (item = 0; item < menu->item_count; item++)
            if (rect_contains(place.x, place.y, &menu->items[item].area))
                return item;
    }
    return 0x100;
}

/* 0:55b7 - Number of the menu item that a key selects, MENU_CANCELLED for Escape, or NO_MENU_ITEM. */
uint16_t menu_item_for_key(Menu *menu, uint8_t key)
{
    uint16_t item;

    key = to_upper(key);
    for (item = 0; item < menu->item_count; item++)
        if (menu->items[item].hotkey == key)
            return item;
    if (key == 27)
        return 0xff;
    return 0x100;
}

/* 0:560e */
void menu_enable(Menu *menu)
{
    menu->active = -1;
    menu_draw_handles(menu);
}

/* 0:5623 */
void menu_disable(Menu *menu)
{
    menu->active = 0;
    menu_erase_handles(menu);
}

/* 0:5638 - Draw a whole menu on one of the MENU_... backgrounds. */
void menu_draw(Menu *menu, uint16_t background)
{
    uint8_t item;

    cursor_push(0);
    if (background == 2)
        draw_box(menu->area.left, menu->area.top, menu->area.right, menu->area.bottom, menu_color);
    else if (background == 1)
        draw_panel(menu->area.left, menu->area.top);
    for (item = 0; item < menu->item_count; item++) {
        if (menu->items[item].disabled)
            text_color = 6;
        else
            text_color = menu->text_color;
        text_draw(menu->items[item].text, menu->items[item].area.left + menu->area.left + 11,
                  menu->items[item].area.top + menu->area.top);
    }
    if (menu->active)
        menu_draw_handles(menu);
    cursor_pop();
}

/* 0:56da - Draw the title and what is in front of the items. */
void menu_draw_handles(Menu *menu)
{
    uint8_t item, line;
    int16_t x, top, bottom;

    draw_color = COLOR_GRAY;
    for (item = 0; item < menu->item_count; item++) {
        x = menu->items[item].area.left + menu->area.left;
        top = menu->items[item].area.top + menu->area.top;
        bottom = menu->items[item].area.bottom + menu->area.top - 1;
        if (mouse_present == 0)
            sprite_draw(menu_button_sprite, x, top + 1);
        else if (menu->one_handle == 0) {
            for (line = 1; line < 4; line++)
                draw_line(line * 2 + x, top, line * 2 + x, bottom);
            draw_line(x + 1, top, x + 7, top);
            draw_line(x + 1, bottom, x + 7, bottom);
        }
    }
    if (menu->one_handle && mouse_present) {
        x = menu->items->area.left + menu->area.left;
        top = menu->items->area.top + menu->area.top;
        bottom = menu->items[(uint8_t)(menu->item_count - 1)].area.bottom + menu->area.top - 1;
        for (line = 0; line < 3; line++) {
            x += 2;
            draw_line(x, top, x, bottom);
        }
        draw_line(x - 5, top, x + 1, top);
        draw_line(x - 5, bottom, x + 1, bottom);
    }
    text_color = menu->text_color ^ 15;
    text_draw_centered(menu->title, (menu->area.right + menu->area.left) / 2, menu->area.top + 6);
}

/* 0:581b - Show that the menu cannot be used now. Single handles stay. */
void menu_erase_handles(Menu *menu)
{
    draw_color = menu_color;
    if (menu->one_handle)
        draw_filled(menu->items->area.left + menu->area.left, menu->items->area.top + menu->area.top,
                    menu->items->area.left + menu->area.left + 8,
                    menu->items[(uint8_t)(menu->item_count - 1)].area.bottom + menu->area.top - 1);
    text_color = 6;
    text_draw_centered(menu->title, (menu->area.right + menu->area.left) / 2, menu->area.top + 6);
}

/* 0:587f - Draw the text of an item again, for example when another one is selected. */
void menu_draw_item(Menu *menu, uint16_t item, int16_t selected)
{
    int16_t x, y;

    if (item != 0xff) {
        cursor_push(0);
        draw_color = menu_color;
        if (menu->items[item].disabled)
            text_color = 6;
        else
            text_color = menu->text_color;
        if (selected) {
            draw_color = COLOR_GRAY;
            text_color = COLOR_WHITE;
        }
        x = menu->items[item].area.left + menu->area.left;
        y = menu->items[item].area.top + menu->area.top;
        text_draw(menu->items[item].text, x + 11, y);
        if (mouse_present == 0)
            draw_filled(x + 2, y + 3, x + 6, y + 5);
        cursor_pop();
    }
}

/* 0:5925 - Let the player move the selection with the arrow keys, starting at an item, until a key
 * chooses one. Returns its number, or MENU_CANCELLED. If no item is selected at first, the arrow
 * keys go to the last one or to the first one. */
uint16_t menu_choose_by_key(Menu *menu, uint16_t item)
{
    uint8_t key;
    uint16_t found;

    menu_draw_item(menu, item, -1);
    help_open(menu);
    for (;;) {
        if (arrows_held && timer0_elapsed() >= player_ticks(10)) {
            timer0_start();
            help_hide();
            menu_draw_item(menu, item, 0);
            if (arrows_held == 8 || arrows_held == 2) {
                if (item == 0)
                    item = menu->item_count;
                item--;
            }
            if (arrows_held == 4 || arrows_held == 1)
                if (menu->item_count == ++item)
                    item = 0;
            menu_draw_item(menu, item, -1);
            if (arrow_repeats == 0)
                arrows_held ^= arrow_last;
        }
        help_follow_item(item);
        key = key_poll();
        switch (key) {
        case 0:
            break;
        default:
            found = menu_item_for_key(menu, key);
            if (found != 0x100) {
                help_close();
                menu_draw_item(menu, item, 0);
                menu_draw_item(menu, found, -1);
                return found;
            }
            break;
        case 13:
        case 16:
        case ' ':
        case '+':
            help_close();
            return item;
        }
    }
}
