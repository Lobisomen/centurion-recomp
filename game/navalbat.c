#include "game.h"

/* 5:b734 - The computer steers the enemy ship. It keeps the Romans in front of its bow and fires
 * when it points at them. When it is close, it only goes on if it can sink them by ramming, or if
 * they would win a fight on board. */
void enemy_ship_decide(void)
{
    int8_t heading, turn, steer, fastest;
    int16_t can_sink, romans_stronger, along, across;

    romans_stronger = can_sink = 0;
    if ((int8_t)(ship_hit_chance[2][ship_type[0]] << 2) >= ship_condition[1])
        can_sink = -1;
    if (ship_courage[1] * (int16_t)ship_men[1] > ship_courage[0] * (int16_t)ship_men[0])
        romans_stronger = -1;
    heading = ship_heading[0];
    if (steering_input[0] == 0) {
        turn = (heading - ship_bearing[0]) & 15;
        if (turn == 8)
            turn = random_below(16);
        steer = steer_towards[turn];
        if (turn == 0)
            ship_fire_long(0);
        if (steer == 0) {
            along = course_weight_x[heading] * (ship_positions[0].x - ship_positions[1].x);
            across = course_weight_y[heading] * (ship_positions[0].y - ship_positions[1].y);
            if (along)
                across = absolute(across);
            if (across)
                along = absolute(along);
            if (across < along)
                steer = course_side[heading];
            else if (across > along)
                steer = -course_side[heading];
        }
        if (can_sink || romans_stronger || ship_distance > 95)
            steering_input[0] = steer;
        if (long_shot_state[1])
            steering_input[0] = random_below(3) - 1;
    }
    {
        if (!can_sink)
            fastest = 2;
        else
            fastest = 3;
    }
    if (fastest < ship_speed_setting[0])
        speed_input[0] = random_below(3) - 1;
    else
        speed_input[0] = random_below(2);
    if (romans_stronger && ship_distance < 85)
        ship_lower_ramp(0);
}

/* 5:b88e - Move a ship by one step, and its oars, when it is time. */
void ship_move(uint16_t ship)
{
    uint16_t timer;
    int16_t step, moved;

    timer = ship * 8 + 2;
    if (ship_move_delay[ship_speed[ship]] < timer_elapsed(timer)) {
        if (ship_speed[ship]) {
            ship_oar_frame[ship]++;
            if (ship_oar_frame[ship] > 6)
                ship_oar_frame[ship] = 0;
        }
        step = ship_move_step[ship_speed[ship]];
        moved = heading_dx(ship_heading[ship]) * step + ship_fraction[ship].x;
        ship_fraction[ship].x = moved & 0xff;
        if (moved < 0)
            ship_fraction[ship].x = -ship_fraction[ship].x;
        ship_positions[ship].x += moved / 256;
        moved = heading_dy(ship_heading[ship]) * step + ship_fraction[ship].y;
        ship_fraction[ship].y = moved & 0xff;
        if (moved < 0)
            ship_fraction[ship].y = -ship_fraction[ship].y;
        ship_positions[ship].y += moved / 256;
        timer_start(timer);
        ship_glide(ship, ship_move_delay[ship_speed[ship]] + 1);
    }
}

/* 5:be38 - Starting positions, both ships at cruising speed. */
void naval_battle_reset(void)
{
    ship_heading[1] = 12;
    ship_heading[0] = 4;
    ship_oar_frame[1] = ship_oar_frame[0] = 6;
    ship_positions[1] = ship_start[0];
    ship_positions[0] = ship_start[1];
    ship_fraction[1] = ship_fraction[0] = battle_place;
    ship_speed_setting[1] = ship_speed_setting[0] = 1;
    ship_speed[1] = ship_speeds[ship_type[1]][1];
    ship_speed[0] = ship_speeds[ship_type[0]][1];
    close_shot_state[1] = close_shot_state[0] = long_shot_state[1] = long_shot_state[0] = steering_input[1] = steering_input[0]
        = speed_input[1] = speed_input[0] = speed_name_time = ramp_time[1] = ramp_time[0] = ship_burning[1] = ship_burning[0] = 0;
    ramming_ship = 1;
    losses_delay = 216;
}

/* 5:c390 - The player: arrow keys for the speed and the rudder, Enter or '+' for the boarding ramp,
 * space or Insert for a long shot. Returns NAVAL_KEY_RETREAT for 'r', otherwise 0. */
uint16_t naval_keys(void)
{
    uint16_t result = 0;

    if (arrows_held) {
        if (arrows_held & 8)
            speed_input[1] = 1;
        if (arrows_held & 4)
            speed_input[1] = -1;
        if (arrows_held & 2)
            steering_input[1] = -1;
        if (arrows_held & 1)
            steering_input[1] = 1;
    }
    switch (key_poll()) {
    case 13:
    case '+':
        ramp_time[1] = 20;
        break;
    case 16:
    case ' ':
        ship_fire_long(1);
        break;
    case 'r':
        result = 4;
        break;
    }
    return result;
}

/* 5:c3fd - Turn a ship by one step if it is moving and enough time has passed. */
void ship_steer(uint16_t ship)
{
    uint16_t timer = ship * 8 + 3;

    if (ship_turn_delay[ship_type[ship]] < timer_elapsed(timer)) {
        if (ship_speed[ship] && steering_input[ship]) {
            ship_heading[ship] += steering_input[ship];
            ship_heading[ship] &= 15;
            timer_start(timer);
        }
        steering_input[ship] = 0;
    }
}

/* 5:c44c - Make a ship faster or slower if enough time has passed since the last change. What one
 * hears is the speed of the Roman ship. */
void ship_change_speed(uint16_t ship)
{
    uint16_t timer = ship * 8 + 4;

    if (ship_speed_delay[ship_type[ship]] < timer_elapsed(timer)) {
        if (speed_input[ship]) {
            ship_speed_setting[ship] += speed_input[ship];
            if (ship_speed_setting[ship] > 4) {
                ship_speed_setting[ship] = 4;
                speed_input[ship] = 0;
            } else if (ship_speed_setting[ship] <= 0) {
                if (ship_oar_frame[ship] != 6)
                    ship_speed_setting[ship]++;
                else
                    speed_input[ship] = ship_speed_setting[ship] = 0;
            } else {
                if (ship == 1)
                    speed_name_time = 10;
                timer_start(timer);
                speed_input[ship] = 0;
            }
        }
        ship_speed[ship] = ship_speeds[ship_type[ship]][ship_speed_setting[ship]];
        switch (ship) {
        case 1:
            if (ship_speed[ship])
                sound_play(speed_sounds[ship_speed_setting[1]]);
            else
                sound_stop();
            break;
        }
    }
}

/* 5:c502 - Movement to the right per step, times 256. heading: 0 to 15. */
int16_t heading_dx(uint16_t heading)
{
    return heading_steps_x[heading];
}

/* 5:c512 - Movement down the screen per step, times 256 (minus the cosine). The original keeps a
 * second table; it is the first one turned by 270 degrees. */
int16_t heading_dy(uint16_t heading)
{
    return heading_steps_y[heading];
}

/* 5:c66b - The heading that leads from one point to another. Tries all of them and takes the one
 * that ends nearest to the target, after the distance between the ships or, if they are far apart,
 * a quarter of it. */
uint8_t heading_to(Point *from, Point *to)
{
    int8_t heading;
    uint8_t best_heading = 0;
    int16_t distance, dx, dy;
    uint32_t best = 150000, square;

    if (ship_distance > 100)
        distance = ship_distance >> 2;
    else
        distance = ship_distance;
    for (heading = 0; heading < 16; heading++) {
        dx = heading_dx(heading) * distance / 256;
        dy = heading_dy(heading) * distance / 256;
        square = (int32_t)absolute(to->x - from->x - dx) * absolute(to->x - from->x - dx)
            + (int32_t)absolute(to->y - from->y - dy) * absolute(to->y - from->y - dy);
        if (square < best) {
            best_heading = heading;
            best = square;
        }
    }
    return best_heading;
}

/* 5:c870 - Shoot straight ahead, at most once in 2 seconds. The flight is made shorter or longer
 * than the distance to the other ship, depending on where that one is heading and whether it is
 * fast. */
void ship_fire_long(uint16_t ship)
{
    uint16_t timer = ship * 8 + 5;
    int16_t shorter, lead;

    if (long_shot_state[ship] == 0 && close_shot_state[ship] == 0 && timer_elapsed(timer) > 144) {
        timer_start(timer);
        long_shot_state[ship] = 0xff;
        missile_heading[ship] = ship_heading[ship];
        missile_positions[ship] = ship_positions[ship];
        missile_fraction[ship] = battle_place;
        long_shot_frame[ship] = 0;
        long_shot_steps[ship] = ship_distance;
        lead = long_shot_lead[absolute(ship_heading[ship] - ship_heading[ship ^ 1])];
        if (lead)
            shorter = (int16_t)ship_distance / lead;
        else
            shorter = 0;
        if (ship_speed[ship ^ 1] < 4)
            shorter /= 2;
        long_shot_steps[ship] = subtract_floored(ship_distance, shorter, 90);
    }
}

/* 5:c955 - Shoot at the other ship if it is near and nothing else is in the air. The missiles fly
 * to just before the target. */
void ship_fire_close(uint16_t ship)
{
    if (close_shot_state[ship] == 0 && long_shot_state[ship] == 0 && ship_distance < 90 && ship_men[ship]) {
        close_shot_state[ship] = 0xff;
        missile_heading[ship + 2] = ship_bearing[ship];
        missile_positions[ship + 2] = ship_positions[ship];
        missile_fraction[ship + 2] = battle_place;
        close_shot_steps[ship] = subtract_floored(ship_distance, 10, 7);
    }
}

/* 5:cc77 */
void missile_move(uint16_t missile, int16_t distance)
{
    int16_t moved;

    moved = heading_dx(missile_heading[missile]) * distance;
    moved += missile_fraction[missile].x;
    missile_fraction[missile].x = moved & 0xff;
    missile_positions[missile].x += moved / 256;
    if (moved < 0)
        missile_fraction[missile].x = -missile_fraction[missile].x;
    moved = heading_dy(missile_heading[missile]) * distance;
    moved += missile_fraction[missile].y;
    missile_fraction[missile].y = moved & 0xff;
    missile_positions[missile].y += moved / 256;
    if (moved < 0)
        missile_fraction[missile].y = -missile_fraction[missile].y;
}

/* 5:cea8 */
int16_t ships_touch(void)
{
    uint16_t enemy_index, enemy_part, part, index, enemy_first;
    int16_t place_x, place_y, enemy_x, enemy_y;
    Circle circle, enemy_circle;
    Rect common;

    if (rect_intersect(&ship_bounds[1], &ship_bounds[0], &common)) {
        place_x = ship_positions[1].x;
        place_y = ship_positions[1].y;
        enemy_x = ship_positions[0].x;
        enemy_y = ship_positions[0].y;
        index = heading_circles[ship_heading[1]] + type_circles[ship_type[1]];
        enemy_first = heading_circles[ship_heading[0]] + type_circles[ship_type[0]];
        for (part = 0; part < 5; part++) {
            circle.x = ship_circle_x[index] + place_x;
            circle.y = ship_circle_y[index] + place_y;
            circle.radius = ship_circle_radius[index];
            index++;
            enemy_index = enemy_first;
            for (enemy_part = 0; enemy_part < 5; enemy_part++) {
                enemy_circle.x = ship_circle_x[enemy_index] + enemy_x;
                enemy_circle.y = ship_circle_y[enemy_index] + enemy_y;
                enemy_circle.radius = ship_circle_radius[enemy_index];
                enemy_index++;
                if (circles_touch(&circle, &enemy_circle))
                    return -1;
            }
        }
    }
    return 0;
}

/* 5:cfa9 */
void ship_update_bounds(int16_t ship)
{
    ship_bounds[ship].left = ship_positions[ship].x - ship_sprites[ship][ship_heading[ship]].hotspot_x;
    ship_bounds[ship].right = ship_bounds[ship].left + ship_sprites[ship][ship_heading[ship]].width;
    ship_bounds[ship].top = ship_positions[ship].y - ship_sprites[ship][ship_heading[ship]].hotspot_y;
    ship_bounds[ship].bottom = ship_bounds[ship].top + ship_sprites[ship][ship_heading[ship]].height;
}

/* 5:d007 - Which of the two ships rams the other? The one that did it last has the advantage. */
void ships_find_rammer(void)
{
    uint16_t other;

    other = ramming_ship ^ 1;
    if (ship_contains(ship_bow_x[ship_type[ramming_ship] * 16 + ship_heading[ramming_ship]] + ship_positions[ramming_ship].x,
                      ship_positions[ramming_ship].y + ship_bow_y[ship_type[ramming_ship] * 16 + ship_heading[ramming_ship]], other) == 0
        && ship_contains(ship_bow_x[ship_type[other] * 16 + ship_heading[other]] + ship_positions[other].x,
                         ship_positions[other].y + ship_bow_y[ship_type[other] * 16 + ship_heading[other]], ramming_ship))
        ramming_ship = other;
}

/* 5:d09a */
int16_t ship_contains(int16_t x, int16_t y, uint16_t ship)
{
    int16_t part, ship_x, ship_y;
    uint16_t index;
    Circle circle;

    if (rect_contains(x, y, &ship_bounds[ship])) {
        ship_x = ship_positions[ship].x;
        ship_y = ship_positions[ship].y;
        index = heading_circles[ship_heading[ship]] + type_circles[ship_type[ship]];
        for (part = 0; part < 5; part++) {
            circle.x = ship_circle_x[index] + ship_x;
            circle.y = ship_circle_y[index] + ship_y;
            circle.radius = ship_circle_radius[index];
            index++;
            if (circle_contains(x, y, &circle))
                return -1;
        }
    }
    return 0;
}

/* 5:d145 - Has the close shot of the other ship hit this one? */
int16_t close_shot_hits(uint16_t target)
{
    int8_t heading;
    uint16_t other, index, part;
    int16_t ship_x, ship_y;
    Circle shot, circle;
    Rect picture, common;
    Sprite *sprite;

    other = target ^ 1;
    heading = missile_heading[other + 2];
    sprite = &missile_sprites[heading + 32];
    picture.left = missile_positions[other + 2].x - sprite->hotspot_x;
    picture.right = sprite->width + picture.left;
    picture.top = missile_positions[other + 2].y - sprite->hotspot_y;
    picture.bottom = sprite->height + picture.top;
    if (rect_intersect(&ship_bounds[target], &picture, &common)) {
        shot.x = close_shot_circle_x[heading] + missile_positions[other + 2].x;
        shot.y = close_shot_circle_y[heading] + missile_positions[other + 2].y;
        shot.radius = close_shot_circle_radius[heading];
        ship_x = ship_positions[target].x;
        ship_y = ship_positions[target].y;
        index = heading_circles[ship_heading[target]] + type_circles[ship_type[target]];
        for (part = 0; part < 5; part++) {
            circle.x = ship_circle_x[index] + ship_x;
            circle.y = ship_circle_y[index] + ship_y;
            circle.radius = ship_circle_radius[index];
            index++;
            if (circles_touch(&shot, &circle))
                return -1;
        }
    }
    return 0;
}

/* 5:d26c - The sea goes on beyond the edge of the screen. When a ship leaves, it is put back and
 * everything else is moved by the same distance: the other ship with its next step, and the
 * missiles in flight. Returns flags for ships that escape because the two are too far apart. */
uint16_t ships_keep_in_sea(void)
{
    uint16_t escapes;
    int16_t roman, enemy, shift;

    roman = ship_correction_y(1);
    escapes = 0;
    enemy = ship_correction_y(0);
    if (roman && enemy) {
        if (same_sign(roman, enemy)) {
            if (enemy < roman)
                enemy = 0;
            else
                roman = 0;
        } else {
            escapes = ship_escapes(1, 1, roman);
            escapes |= ship_escapes(0, 1, enemy);
        }
    }
    ship_positions[1].y += roman;
    roman <<= 8;
    ship_fraction[0].y += roman;
    ship_positions[0].y += enemy;
    enemy <<= 8;
    ship_fraction[1].y += enemy;
    shift = enemy + roman;
    missile_fraction[1].y += shift;
    missile_fraction[0].y += shift;
    missile_fraction[3].y += shift;
    missile_fraction[2].y += shift;
    roman = ship_correction_x(1);
    enemy = ship_correction_x(0);
    if (roman && enemy) {
        if (same_sign(roman, enemy)) {
            if (enemy < roman)
                enemy = 0;
            else
                roman = 0;
        } else {
            escapes |= ship_escapes(1, 0, roman);
            escapes |= ship_escapes(0, 0, enemy);
        }
    }
    ship_positions[1].x += roman;
    shift = roman << 8;
    ship_fraction[0].x += shift;
    ship_positions[0].x += enemy;
    ship_fraction[1].x += enemy << 8;
    shift += enemy << 8;
    missile_fraction[1].x += shift;
    missile_fraction[0].x += shift;
    missile_fraction[3].x += shift;
    missile_fraction[2].x += shift;
    return escapes;
}

/* 5:d367 - When both ships are pushed back from opposite edges, does this one try to leave? It does
 * if it is heading for the edge, up to 67.5 degrees either way. Returns a flag for the ship, or 0. */
uint16_t ship_escapes(uint16_t ship, uint16_t axis, int16_t correction)
{
    int16_t outwards, turn;

    if (correction < 0)
        outwards = outwards_after[axis];
    else
        outwards = outwards_before[axis];
    turn = absolute(outwards - ship_heading[ship]);
    return turn >= 4 && turn <= 12 ? 0 : escape_flags[ship];
}

/* 5:d3b7 */
int16_t ship_correction_y(int16_t ship)
{
    int16_t correction = 0;

    if (ship_positions[ship].y < 15)
        correction = 15 - ship_positions[ship].y;
    else if (ship_positions[ship].y > 170)
        correction = 170 - ship_positions[ship].y;
    return correction;
}

/* 5:d3e9 */
int16_t ship_correction_x(int16_t ship)
{
    int16_t correction = 0;

    if (ship_positions[ship].x < 15)
        correction = 15 - ship_positions[ship].x;
    else if (ship_positions[ship].x > 304)
        correction = 304 - ship_positions[ship].x;
    return correction;
}

/* 5:d943 - The part of a ship that can be hit. Returns `hull`. */
Rect ship_hull_on_screen(uint16_t ship)
{
    Rect hull;

    hull = ship_hull[ship_type[ship]];
    hull.left += ship_positions[ship].x;
    hull.top += ship_positions[ship].y;
    hull.right += ship_positions[ship].x;
    hull.bottom += ship_positions[ship].y;
    hull.bottom = hull.bottom > 185 ? 185 : hull.bottom;
    return hull;
}

/* 5:d9a6 - Rectangle around a ship and its oars at rest. Returns `outline`. */
Rect ship_outline(uint16_t ship)
{
    Sprite *sprites, *sprite, *oars;
    Rect picture, oar_picture, outline;

    sprites = ship_sprites[ship];
    sprite = &sprites[ship_heading[ship]];
    picture.left = ship_positions[ship].x - sprite->hotspot_x;
    picture.right = sprite->width + picture.left;
    picture.top = ship_positions[ship].y - sprite->hotspot_y;
    picture.bottom = sprite->height + picture.top;
    if (ship_heading[ship] < 8)
        oars = oar_sprites[0] + oar_first_frame[ship_heading[ship]] + 6;
    else
        oars = oar_sprites[1] + oar_first_frame[ship_heading[ship]] - 50;
    oar_picture.left = ship_positions[ship].x - oars->hotspot_x;
    oar_picture.right = oars->width + oar_picture.left;
    oar_picture.top = ship_positions[ship].y - oars->hotspot_y;
    oar_picture.bottom = oars->height + oar_picture.top;
    rect_union(&picture, &oar_picture, &outline);
    return outline;
}
