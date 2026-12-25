#include "game.h"

/* 0:2af6 */
void map_draw_fleets(void)
{
    uint16_t number;
    uint8_t area;
    Sprite *sprite;

    for (number = 0; number < 6; number++)
        if (fleets[number].status != 0xff) {
            area = fleets[number].sea_zone;
            sprite = roman_fleet_sprite;
            if (number >= 3)
                sprite = foreign_fleet_sprite;
            sprite_draw(sprite, map_places[area].x, map_places[area].y);
        }
}

/* 0:4238 */
void map_draw_legions(void)
{
    uint16_t number;
    uint8_t area;
    Sprite *sprite;

    for (number = 0; number < 12; number++)
        if (legions[number].type != 0xff) {
            sprite = legion_at_sea_sprite;
            area = legions[number].province;
            if (area < 27)
                sprite = legion_sprite;
            sprite_draw(sprite, map_places[area].x, map_places[area].y);
        }
}

/* 0:496a - Show the map with everything on it. The mouse moves to an area, or stays where it is for
 * NO_AREA. */
void map_show(uint8_t area)
{
    uint16_t number;
    Archive archive;

    cursor_push(0);
    if (background_files[0].loaded == 0 && archive_open(5, &archive)) {
        background_load(0, &archive);
        archive_close(&archive);
    }
    mouse_limit_x(0, 311);
    mouse_limit_y(0, 185);
    if (area != 0xff)
        mouse_move_to(map_places[area].x, map_places[area].y);
    draw_to_hidden_screen();
    surface_draw(&draw_target, &battle_place, &backgrounds[0]);
    if (flood_memory_reserve()) {
        for (number = 0; number <= 26; number++)
            if (provinces[number].status)
                flood_fill(province_fill_places[number].x, province_fill_places[number].y, 9);
        flood_memory_free();
    }
    map_draw_year(turn_number);
    map_draw_end_turn();
    map_draw_fleets();
    map_draw_legions();
    map_draw_invaders();
    draw_to_visible_screen();
    screen_show_area(0, 0, 319, 199);
    sound_play(1);
    cursor_pop();
}

/* 0:4a44 - Every turn is one year; the game starts in 275 BC. */
void map_draw_year(int16_t turn)
{
    int16_t x;
    char *ending;

    x = (year_box.right + year_box.left) / 2;
    int_to_text(absolute(275 - turn), file_buffer);
    ending = " BC";
    if (275 - turn <= 0)
        ending = " AD";
    strcat(file_buffer, ending);
    draw_box(year_box.left, year_box.top, year_box.right, year_box.bottom, menu_color);
    text_color = COLOR_WHITE;
    text_draw_centered(file_buffer, x, year_box.top + 4);
}

/* 0:4ac6 */
void map_draw_end_turn(void)
{
    draw_box(end_turn_button.left, end_turn_button.top, end_turn_button.right, end_turn_button.bottom, menu_color);
    text_color = COLOR_WHITE;
    text_draw("End Turn", end_turn_button.left + 5, end_turn_button.top + 4);
}

/* 0:53e1 - An invader at sea looks like a fleet. The crews of the foreign fleets are left out,
 * because the fleets have their own markers. */
void map_draw_invaders(void)
{
    uint16_t number, area;
    Sprite *sprite;

    for (number = 0; number < 11; number++)
        if (invaders[number].army.active) {
            area = invaders[number].area;
            if (area < 27)
                sprite = invader_sprite;
            else
                sprite = foreign_fleet_sprite;
            sprite_draw(sprite, map_places[area].x, map_places[area].y);
        }
}

/* 0:6c8b - The province or sea zone at a point of the map, or NO_AREA. */
uint8_t map_area_at(int16_t x, int16_t y)
{
    int16_t end, next;
    uint8_t *row, area;

    next = end = 0;
    row = map_rows[y];
    while (end < 319) {
        area = row[next];
        next++;
        end += row[next];
        next++;
        if (x < end)
            break;
    }
    if (area == 0xfe) {
        message_show(hidden_village_text);
        area = 0xff;
    }
    return area;
}
