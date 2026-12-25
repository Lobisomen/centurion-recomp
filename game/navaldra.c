#include "game.h"

/* 5:b977 */
void ship_draw(uint16_t ship)
{
    int16_t x, y, heading, frame;
    Sprite *sprites;

    x = ship_positions[ship].x;
    y = ship_positions[ship].y;
    heading = ship_heading[ship];
    frame = (int8_t)ship_oar_frame[ship] + oar_first_frame[heading];
    if (heading < 8)
        sea_battle_draw_on_ship(oar_sprites[0] + frame, x, y, ship);
    else
        sea_battle_draw_on_ship(oar_sprites[1] + frame - 56, x, y, ship);
    sprites = ship_sprites[ship];
    sea_battle_draw_on_ship(&sprites[heading], x, y, ship);
    if (ship_burning[ship])
        ship_burn(ship);
}

/* 5:b9fe - Draw both ships, with the ramming one on top. */
void ships_draw(void)
{
    uint16_t other;
    int16_t x, y, heading, other_x, other_y, other_heading, frame, other_frame;
    Sprite *sprites;

    other = ramming_ship ^ 1;
    other_x = ship_positions[other].x;
    other_y = ship_positions[other].y;
    other_heading = ship_heading[other];
    other_frame = (int8_t)ship_oar_frame[other] + oar_first_frame[other_heading];
    if (other_heading < 8)
        sea_battle_draw_on_ship(oar_sprites[0] + other_frame, other_x, other_y, other);
    else
        sea_battle_draw_on_ship(oar_sprites[1] + other_frame - 56, other_x, other_y, other);
    x = ship_positions[ramming_ship].x;
    y = ship_positions[ramming_ship].y;
    heading = ship_heading[ramming_ship];
    frame = (int8_t)ship_oar_frame[ramming_ship] + oar_first_frame[heading];
    if (heading < 8)
        sea_battle_draw_on_ship(oar_sprites[0] + frame, x, y, ramming_ship);
    else
        sea_battle_draw_on_ship(oar_sprites[1] + frame - 56, x, y, ramming_ship);
    sprites = ship_sprites[other];
    sea_battle_draw_on_ship(&sprites[other_heading], other_x, other_y, other);
    if (ship_burning[other])
        ship_burn(other);
    sprites = ship_sprites[ramming_ship];
    sea_battle_draw_on_ship(&sprites[heading], x, y, ramming_ship);
    if (ship_burning[ramming_ship])
        ship_burn(ramming_ship);
}

/* 5:bb0e - Draw the boarding ramp on the side where the other ship is. Returns the ship's number in
 * ship_boards if the ramp reaches the other one, otherwise 0. With the other ship exactly ahead or
 * astern, the ramp is pulled in at once. */
uint16_t ship_lower_ramp(uint16_t ship)
{
    int16_t angle, x, y, reached;
    int8_t heading;
    uint8_t picture;

    picture = 255;
    reached = 0;
    if (ramp_time[ship]) {
        ramp_time[ship]--;
        heading = ship_heading[ship];
        angle = (heading - ship_bearing[ship]) & 15;
        if (angle > 0 && angle < 8) {
            picture = ramp_direction[0][heading] + 58;
            x = ramp_places[0].x[ship_type[ship]][heading];
            y = ramp_places[0].y[ship_type[ship]][heading];
        }
        if (angle > 8) {
            picture = ramp_direction[1][heading] + 58;
            x = ramp_places[1].x[ship_type[ship]][heading];
            y = ramp_places[1].y[ship_type[ship]][heading];
        }
        if (picture != 255) {
            x += ship_positions[ship].x;
            y += ship_positions[ship].y;
            sea_battle_draw_on_ship(missile_sprites + picture, x, y, ship);
            x += ramp_end_x[(uint8_t)(picture - 58)];
            y += ramp_end_y[(uint8_t)(picture - 58)];
            reached = ship_contains(x, y, ship ^ 1);
        } else
            ramp_time[ship] = 0;
    }
    if (reached)
        return ship_boards[ship];
    return 0;
}

/* 5:c745 - The condition of both ships, and between them the men on board. After a change of the
 * speed, its name is shown instead for some time. */
void naval_draw_status(void)
{
    int16_t length;

    visible_screen.clip.bottom = hidden_screen.clip.bottom = draw_target.clip.bottom = 199;
    if (ship_condition[0] <= 0) {
        ship_condition[0] = 0;
        ship_men[0] = 0;
    }
    length = ship_condition[0] * 115 / 60;
    draw_color = COLOR_RED;
    draw_filled(0, 190, length, 196);
    draw_color = menu_color;
    draw_filled(length, 190, 115, 196);
    if (ship_condition[1] <= 0) {
        ship_condition[1] = 0;
        ship_men[1] = 0;
    }
    length = ship_condition[1] * 115 / 60;
    draw_color = COLOR_RED;
    draw_filled(319, 190, 319 - length, 196);
    draw_color = menu_color;
    draw_filled(319 - length, 190, 204, 196);
    draw_filled(119, 193, 199, 199);
    text_color = COLOR_BLACK;
    if (speed_name_time == 0) {
        text_draw_centered("MEN", 159, 193);
        text_draw_number(ship_men[1], 174, 193);
        text_draw_number_right(ship_men[0], 144, 193);
    } else {
        speed_name_time--;
        text_draw_centered(ship_speed_names[(int8_t)ship_speed_setting[1]], 159, 193);
    }
    visible_screen.clip.bottom = hidden_screen.clip.bottom = draw_target.clip.bottom = 185;
}

/* 5:cd08 - Draw what a ship has fired. */
void missiles_draw(uint16_t ship)
{
    int8_t frame;

    if (long_shot_state[ship]) {
        frame = long_shot_frame[ship];
        if (long_shot_state[ship] != 1)
            frame += missile_heading[ship];
        sea_battle_draw_shot(missile_sprites + frame, ship, 15, long_shot_state[ship] == 1 ? 0 : long_shot_steps[ship], 7);
    }
    if (close_shot_state[ship])
        sea_battle_draw_shot(missile_sprites + (int8_t)(missile_heading[ship + 2] + 32), ship + 2, 6, close_shot_steps[ship], 9);
}

/* 5:cd75 - A burning ship loses one point of its condition every 16 pictures. */
void ship_burn(uint16_t ship)
{
    ship_burning[ship]--;
    if ((ship_burning[ship] & 15) == 0)
        ship_condition[ship]--;
    if (++fire_frame[ship] >= 3)
        fire_frame[ship] = 0;
    sea_battle_draw_on_ship(missile_sprites + (int8_t)(fire_frame[ship] + 48), ship_positions[ship].x, ship_positions[ship].y, ship);
}

/* 5:d8c5 - Move a shark one pixel to the right. It comes up (frames 0 to 4), stays for a while and
 * goes down again (5 to 7). */
void shark_draw(uint16_t shark)
{
    if (shark_sprites) {
        sea_draw(shark_x[shark] - 5, shark_y[shark] - 3, shark_x[shark] + 4, shark_y[shark] + 2);
        sprite_draw(shark_sprites + shark_frame[shark], ++shark_x[shark], shark_y[shark]);
        shark_frame[shark]++;
        if (shark_frame[shark] == 5) {
            if (random_below(10))
                shark_frame[shark] = 2;
        } else if (shark_frame[shark] == 8)
            shark_frame[shark] = 0;
    }
}

/* 5:dcb8 - Count the ships of both fleets and show the numbers. */
void naval_draw_totals(uint8_t roman_fleet, uint8_t enemy_fleet)
{
    uint16_t type;

    for (type = roman_ship_total = enemy_ship_total = 0; type < 3; type++) {
        roman_ship_total += fleets[roman_fleet].ships[type];
        enemy_ship_total += fleets[enemy_fleet].ships[type];
    }
    visible_screen.clip.bottom = hidden_screen.clip.bottom = draw_target.clip.bottom = 199;
    draw_color = menu_color;
    text_color = COLOR_BLACK;
    text_draw_number_on_field(roman_ship_total, 174, 187, 25);
    text_draw_number_right_on_field(enemy_ship_total, 144, 187, 25);
    visible_screen.clip.bottom = hidden_screen.clip.bottom = draw_target.clip.bottom = 185;
}
