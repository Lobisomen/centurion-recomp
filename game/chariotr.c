#include "game.h"

/* 4:b110 */
void track_marks_scatter(void)
{
    uint16_t number;

    for (number = 0; number < 10; number++) {
        track_marks[number].x = random_below(77) * 4 + 5;
        track_marks[number].y = 45;
        track_marks[number].y = random_below(109) + 45;
        track_marks[number].looks = random_below(0xffff);
    }
}

/* 4:b490 - Carry out the action of a chariot and draw it. */
void chariot_act(int16_t chariot, int16_t old_y)
{
    switch (chariots[chariot].action) {
    case 0:
    case ACTION_MOVE_LEFT:
    case ACTION_MOVE_RIGHT:
        if (chariots[chariot].action == ACTION_MOVE_RIGHT) {
            if (!chariot_move_right(chariot) && chariot_contacts[1][0])
                chariot_ram_area(chariot, 1);
        } else if (chariots[chariot].action == ACTION_MOVE_LEFT) {
            if (!chariot_move_left(chariot) && chariot_contacts[2][0])
                chariot_ram_area(chariot, 2);
        }
        if (chariot_positions[chariot].y > old_y && chariot_contacts[5][0]) {
            chariot_positions[chariot].y = old_y;
            chariot_ram_area(chariot, 5);
        }
        if (chariot_positions[chariot].y < old_y && chariot_contacts[4][0]) {
            chariot_positions[chariot].y = old_y;
            chariot_ram_area(chariot_contacts[4][0] & 15, 5);
        }
        break;
    case ACTION_SLOW_DOWN:
        if (!chariot_slow_down(chariot))
            chariot_ram_area(chariot, 5);
        break;
    }
    if ((chariot_nodes[chariot]->next->visible && chariot_nodes[chariot]->next->frame == 0)
            || (chariot_nodes[chariot]->next->next->visible && chariot_nodes[chariot]->next->next->frame == 0)) {
        if (chariots[chariot].max_speed < chariots[chariot].speed) {
            chariots[chariot].speed = chariots[chariot].max_speed;
            if (chariot == 3)
                player_speed_changed = -1;
        }
        switch (chariots[chariot].action) {
        case 0:
        case ACTION_SLOW_DOWN:
        case ACTION_MOVE_LEFT:
        case ACTION_MOVE_RIGHT:
            chariot_show_driver(chariot, 0);
            break;
        case ACTION_HIT_LEFT:
            if (chariot_contacts[3][0]) {
                chariot_hit(chariot, 3);
                chariot_show_driver(chariot, 2);
            } else
                chariots[chariot].action = ACTION_WHIP;
            break;
        case ACTION_HIT_RIGHT:
            if (chariot_contacts[0][0]) {
                chariot_hit(chariot, 0);
                chariot_show_driver(chariot, 3);
            } else
                chariots[chariot].action = ACTION_WHIP;
            break;
        case ACTION_CRASH:
            chariot_nodes[chariot]->next->visible = 0;
            chariot_nodes[chariot]->next->next->visible = -1;
            break;
        }
        if (chariots[chariot].action == ACTION_WHIP && chariot_contacts[4][0] == 0) {
            if (chariots[chariot].stamina) {
                chariot_speed_up(chariot, random_below(10) + 10);
                chariots[chariot].stamina--;
                if (chariot == 3)
                    player_stamina_changed = -1;
            } else
                chariot_speed_up(chariot, random_below(10));
            chariot_show_driver(chariot, 1);
            stamina_changed_at[chariot] = race_clock;
        }
        chariots[chariot].shown_action = chariots[chariot].action;
        chariots[chariot].action = 0;
        if (chariots[chariot].shown_action == ACTION_CRASH)
            chariots[chariot].action = ACTION_LIE_WRECKED;
        else if (chariots[chariot].shown_action == ACTION_LIE_WRECKED) {
            chariot_nodes[chariot]->next->next->visible = 0;
            chariot_nodes[chariot]->next->next->next->visible = -1;
            chariots[chariot].action = ACTION_LIE_WRECKED;
        }
    }
    sprite_tree_draw(chariot_nodes[chariot], chariot_positions[chariot].x, chariot_positions[chariot].y);
}

/* 4:b802 - The caller applies the top speed afterwards. */
int16_t chariot_speed_up(uint16_t chariot, uint16_t amount)
{
    uint16_t speed;

    if (chariot_contacts[4][0] == 0) {
        speed = chariots[chariot].speed + amount;
        chariots[chariot].speed = speed < 20 ? 20 : speed;
        if (chariot == 3)
            player_speed_changed = -1;
        return -1;
    }
    return 0;
}

/* 4:b840 */
int16_t chariot_slow_down(uint16_t chariot)
{
    int16_t speed;

    if (chariot_contacts[5][0] == 0) {
        speed = chariots[chariot].speed - 5;
        chariots[chariot].speed = speed < 20 ? 20 : speed;
        if (chariot == 3)
            player_speed_changed = -1;
        return -1;
    }
    return 0;
}

/* 4:b87e */
int16_t chariot_move_right(uint16_t chariot)
{
    if (chariot_contacts[0][0] == 0 && chariot_contacts[1][0] == 0) {
        chariot_positions[chariot].x += 2;
        chariot_positions[chariot].x = chariot_positions[chariot].x > 280 ? 280 : chariot_positions[chariot].x;
        return -1;
    }
    return 0;
}

/* 4:b8b6 */
int16_t chariot_move_left(uint16_t chariot)
{
    if (chariot_contacts[3][0] == 0 && chariot_contacts[2][0] == 0) {
        chariot_positions[chariot].x -= 2;
        chariot_positions[chariot].x = chariot_positions[chariot].x < 0 ? 0 : chariot_positions[chariot].x;
        return -1;
    }
    return 0;
}

/* 4:b8ec - The driver of a chariot hits whoever is touching it in one of the areas on its sides.
 * The other driver gets tired, or his wheels are damaged if nothing else is within reach. The
 * original also wants to make the other chariot faster by up to 9, as if its horses had felt the whip,
 * and note the time. But it forgets to take CONTACT_BODY off the number and changes memory behind the
 * two tables instead. Only one of those changes matters here: the time ends up in chariot_contacts.
 * bugs_are_fixed does not change this, because a hit would then help the other one. */
void chariot_hit(uint16_t chariot, uint16_t area)
{
    uint8_t first, second, hit;

    if (chariots[chariot].racing) {
        first = chariot_contacts[area][0];
        second = chariot_contacts[area][1];
        hit = first;
        if (second & CONTACT_BODY && first & CONTACT_WHEELS)
            hit = second;
        if (hit & CONTACT_WHEELS)
            chariot_damage_wheels(hit & 15, 1);
        else if (hit & CONTACT_BODY) {
            /* The original does not take CONTACT_BODY off the number here, and that is 16 chariots too many. So the
             * speed of the other one never changes, and the time is written into chariot_contacts. */
            random_below(10);
            memcpy(chariot_contacts[hit - CONTACT_BODY], &race_clock, sizeof race_clock);
            chariot_tire(hit & 15, 1);
        }
    }
}

/* 4:b9a7 - Drive against whoever is touching the chariot in an area, preferably against the wheels.
 * If there is nobody, chariot 0 is hit instead, wherever it is. */
void chariot_ram_area(uint16_t chariot, uint16_t area)
{
    uint8_t first, second, hit;

    if (chariots[chariot].racing) {
        first = chariot_contacts[area][0];
        second = chariot_contacts[area][1];
        hit = first;
        if (second & 0x20 && first & 0x10)
            hit = second;
        chariot_ram(chariot, hit & 15, hit & 0x20);
    }
}

/* 4:b9f9 - Drive against another chariot, with two chances to do damage. Heavy chariots are better
 * at it. */
void chariot_ram(uint16_t chariot, uint16_t other, uint16_t wheels)
{
    int16_t number;
    uint8_t damage;

    damage = 0;
    for (number = 0; number < 2; number++)
        if (random_below(100) < ram_chance[chariots[chariot].type])
            damage++;
    if (damage) {
        if (wheels)
            chariot_damage_wheels(other, damage);
        else
            chariot_tire(other, 1);
    }
}

/* 4:ba58 - Show one of the four pictures of the driver, unless the last action is still being
 * shown. */
void chariot_show_driver(uint16_t chariot, int16_t picture)
{
    SpriteNode *first, *node;
    int16_t number;

    if (chariots[chariot].shown_action != (uint8_t)picture && chariots[chariot].shown_action != ACTION_CRASH) {
        first = node = chariot_nodes[chariot]->next->child;
        if (chariots[chariot].shown_action >= 4 && chariots[chariot].shown_action <= 7) {
            if (chariots[chariot].shown_action == ACTION_CRASH)
                for (number = 0; number <= 3; number++) {
                    node->visible = 0;
                    if (node->next)
                        node = node->next;
                }
        } else {
            for (number = 0; number <= 3; number++) {
                node->visible = 0;
                if (node->next)
                    node = node->next;
            }
            for (number = 0; number < picture; number++)
                if (first->next)
                    first = first->next;
            first->visible = -1;
        }
    }
}

/* 4:baf5 - Move a chariot up or down the screen to where it belongs, as seen from the player's
 * chariot. Small changes are made in steps of 4 pixels. Returns whether the chariot is on the
 * screen. */
int16_t chariot_scroll(uint16_t chariot)
{
    int16_t distance, y, step;

    distance = track_positions[3].shown - track_positions[chariot].shown;
    if (distance > 0) {
        if (distance > 184)
            distance -= 368;
    } else if (distance < -184)
        distance += 368;
    y = distance * 8 + 100;
    if (absolute(distance) > 24)
        chariot_positions[chariot].y = y;
    else if ((chariot_positions[chariot].y > 170 && y > 170) || (chariot_positions[chariot].y < -22 && y < -22))
        chariot_positions[chariot].y = y;
    else {
        if (chariot_positions[chariot].y > 170)
            chariot_positions[chariot].y = 170;
        else if (chariot_positions[chariot].y < -22)
            chariot_positions[chariot].y = -22;
        step = absolute(y - chariot_positions[chariot].y);
        if (step > 4)
            step = 4;
        if (chariot_positions[chariot].y > y)
            chariot_positions[chariot].y -= step;
        else if (chariot_positions[chariot].y < y)
            chariot_positions[chariot].y += step;
    }
    if (chariot_positions[chariot].y <= 170 && chariot_positions[chariot].y >= -22)
        return -1;
    return 0;
}

/* 4:bbdd - Select the pictures for a type of chariot, and hide the wreck. */
void chariot_set_type(uint8_t type, uint16_t chariot)
{
    chariot_nodes[chariot]->next->sprite = chariot_sprites + chariot_first_sprite[type];
    chariot_nodes[chariot]->next->next->sprite = chariot_sprites + wreck_first_sprite[type];
    chariot_nodes[chariot]->next->next->frame_offsets = wreck_offsets[type];
    chariot_nodes[chariot]->next->visible = -1;
    chariot_nodes[chariot]->next->next->visible = 0;
}

/* 4:bcd0 - Give every part of a chariot its picture. `sprites` lists the picture numbers in the
 * order parent, children, next; `part` counts along. */
void chariot_parts_set(SpriteNode *node, uint8_t *sprites, uint8_t *part)
{
    while (node) {
        node->sprite = chariot_sprites + sprites[*part];
        node->visible = chariot_part_visible[*part];
        (*part)++;
        if (node->child)
            chariot_parts_set(node->child, sprites, part);
        node = node->next;
    }
}

/* 4:d1aa - What the curves do to all chariots: those on the outside have a longer way, and whoever
 * is too fast swings out, slides to the outside or crashes. */
void chariots_take_curves(void)
{
    uint16_t n;
    int16_t before, curve;
    uint8_t lane, limit, first, second;
    int8_t room, pull;

    for (n = 0; n < 4; n++)
        if (chariots[n].racing && chariots[n].shown_action != ACTION_CRASH && chariots[n].action != ACTION_CRASH) {
        curve = before = 0;
        if (track_positions[n].now > 338 || (track_positions[n].now > 142 && track_positions[n].now < 172))
            before = -1;
        if ((track_positions[n].now && track_positions[n].now < 42)
                || (track_positions[n].now > 172 && track_positions[n].now < 213))
        curve = -1;
        if (!curve && !before) {
            chariot_nodes[n]->next->x = chariots[n].swing = chariots[n].swing - 3 < 0 ? 0 : chariots[n].swing - 3;
            chariots[n].pace = chariots[n].speed;
        } else {
            lane = chariot_positions[n].x / 16;
            limit = (lane + 15) * 4;
            /* the compiler turns the - a / b into + a / -b */
            if (curve)
                chariots[n].pace = chariots[n].speed - curve_loss[lane] * chariots[n].speed / ((lane + 15) * 4);
            room = limit - chariots[n].speed;
            pull = room > 0 ? 15 - ((int8_t)(room / 4) > 15 ? 15 : (int8_t)(room / 4)) : 15;
            if (pull > chariots[n].swing)
                chariots[n].swing = chariots[n].swing + 3 > pull ? pull : chariots[n].swing + 3;
            else if (pull < chariots[n].swing)
                chariots[n].swing = chariots[n].swing - 3 < pull ? pull : chariots[n].swing - 3;
            if (chariots[n].swing < 0)
                chariots[n].swing = 0;
            if (room < 0) {
                pull = absolute(room);
                if (curve && (int8_t)random_below(15) < pull)
                    chariots[n].action = ACTION_CRASH;
            }
            if (curve && pull > 8) {
                chariot_find_contacts(n);
                first = chariot_contacts[1][0];
                second = chariot_contacts[1][1];
                if (chariots[n].shown_action != ACTION_LIE_WRECKED) {
                    if (first & CONTACT_WHEELS) {
                        chariot_ram(n, first & 15, -1);
                        chariot_ram(first & 15, n, -1);
                    } else if (second & CONTACT_WHEELS) {
                        chariot_ram(n, second & 15, -1);
                        chariot_ram(second & 15, n, -1);
                    }
                }
                if (first == 0 && second == 0 && lane < 14)
                    chariot_positions[n].x += (int8_t)(pull / 8) + 1;
            }
            chariot_nodes[n]->next->x = chariots[n].swing > 15 ? 15 : chariots[n].swing;
        }
    }
}

/* 4:d56e - Without wheels the chariot crashes. */
void chariot_damage_wheels(uint16_t chariot, int8_t amount)
{
    if (chariots[chariot].wheels > amount)
        chariots[chariot].wheels -= amount;
    else
        chariots[chariot].wheels = 0;
    if (chariot == 3)
        player_wheels_changed = -1;
    if (chariots[chariot].wheels <= 0 && chariots[chariot].shown_action != 11)
        chariots[chariot].action = 11;
}

/* 4:d5c0 - Also applies the top speed. */
void chariot_tire(uint16_t chariot, int8_t amount)
{
    if (chariots[chariot].stamina > amount)
        chariots[chariot].stamina -= amount;
    else
        chariots[chariot].stamina = 0;
    if (chariot == 3)
        player_stamina_changed = -1;
    chariots[chariot].speed = chariots[chariot].max_speed > chariots[chariot].speed ? chariots[chariot].speed : chariots[chariot].max_speed;
}

/* There is room for two contacts in an area. A third one goes into the list of the next area, as in the original; but
 * after the last area it is left out. */
static void contact_note(uint16_t area, int16_t count, uint8_t contact)
{
    uint16_t place = area * 2 + count;

    if (place < sizeof chariot_contacts)
        chariot_contacts[place / 2][place % 2] = contact;
}

/* 4:d611 - Which parts of other chariots are touching this one? An area has room for two of them.
 * The original does not check that, so further ones go to the next area and stay there unless that
 * one has its own. After the last area it changes the number of laps driven, which is not done
 * here. */
void chariot_find_contacts(uint16_t chariot)
{
    int16_t row, other;
    uint16_t area;
    int16_t count, number, x, y;
    Rect rect, bodies[4], wheels[4];

    for (row = 0; row < 6; row++)
        for (other = 0; other < 2; other++)
            chariot_contacts[row][other] = 0;
    for (number = 0; number < 4; number++) {
        bodies[number] = chariot_body;
        bodies[number].left += chariot_positions[number].x;
        bodies[number].top += chariot_positions[number].y;
        bodies[number].right += chariot_positions[number].x;
        bodies[number].bottom += chariot_positions[number].y;
        wheels[number] = chariot_wheels;
        wheels[number].left += chariot_positions[number].x;
        wheels[number].top += chariot_positions[number].y;
        wheels[number].right += chariot_positions[number].x;
        wheels[number].bottom += chariot_positions[number].y;
    }
    x = chariot_positions[chariot].x;
    y = chariot_positions[chariot].y;
    for (area = 0; area < 6; area++) {
        rect = contact_areas[area];
        rect.left += x;
        rect.top += y;
        rect.right += x;
        rect.bottom += y;
        count = 0;
        for (other = 0; other < 4; other++)
            if (chariot != (uint16_t)other && chariots[other].racing) {
                if (rect_intersect(&rect, &bodies[other], 0))
                    contact_note(area, count++, (other & 15) | CONTACT_BODY);
                if (rect_intersect(&rect, &wheels[other], 0))
                    contact_note(area, count++, (other & 15) | CONTACT_WHEELS);
            }
    }
}

/* 4:da8a - A driver from anywhere, in any chariot. Half of them are steady, a quarter aggressive
 * and a quarter cautious. */
void driver_create(uint16_t chariot)
{
    int8_t temper;

    chariots[chariot].home = random_below(27);
    chariots[chariot].type = random_below(3);
    temper = random_below(4);
    temper = temper == 3 ? 1 : temper;
    driver_temper[chariot] = temper;
    driver_skill[chariot] = random_below(11) + rival_level - 5;
}

/* 4:daea - Choose the next action of the computer drivers. */
void drivers_decide(void)
{
    uint16_t n, distance, farthest = 0, choice; /* the original gives farthest no first value */
    int16_t behind, before, curve, luck, mistake;
    uint8_t lane, speed;

    for (n = 0; n < 4; n++) {
        distance = (chariots[n].laps + 1) * 368 + track_positions[n].shown;
        if (distance > farthest)
            farthest = distance;
    }
    for (n = 0; n < 3; n++)
        if (chariots[n].racing && chariots[n].shown_action != ACTION_CRASH && chariots[n].shown_action != ACTION_LIE_WRECKED) {
            curve = before = behind = 0;
            if (track_positions[n].now > 338 || (track_positions[n].now > 142 && track_positions[n].now < 172))
                before = -1;
            if ((track_positions[n].now && track_positions[n].now < 42)
                    || (track_positions[n].now > 172 && track_positions[n].now < 213))
                curve = -1;
            if ((uint16_t)((chariots[n].laps + 1) * 368 + track_positions[n].shown) < farthest) {
                behind = -1;
                if (chariots[3].shown_action == ACTION_LIE_WRECKED) {
                    chariots[n].action = ACTION_SLOW_DOWN;
                    continue;
                }
            }
            lane = chariot_positions[n].x / 16 > 15 ? 15 : chariot_positions[n].x / 16;
            speed = (lane + 14) * 4;
            chariot_find_contacts(n);
            if (!before && !curve) {
                if (held_action_time[n]) {
                    if (--held_action_time[n] == 0)
                        held_action[n] = 0;
                    chariots[n].action = held_action[n];
                } else if (!driver_attack_right(n) && !driver_attack_left(n)) {
                    if (chariot_contacts[4][0]) {
                        if (lane < 7) {
                            held_action[n] = chariots[n].action = ACTION_MOVE_RIGHT;
                            held_action_time[n] = 25;
                        } else {
                            held_action[n] = chariots[n].action = ACTION_MOVE_LEFT;
                            held_action_time[n] = 25;
                        }
                    } else if (!behind && (uint8_t)(chariots[n].max_speed + 10) <= chariots[n].speed) {
                        choice = random_below(10);
                        if (choice > 6) {
                            held_action[n] = chariots[n].action = ACTION_MOVE_RIGHT;
                            held_action_time[n] = 25;
                        } else if (choice > 2) {
                            held_action[n] = chariots[n].action = ACTION_MOVE_LEFT;
                            held_action_time[n] = 25;
                        } else {
                            held_action[n] = chariots[n].action = 0;
                            held_action_time[n] = 25;
                        }
                    } else if (lane > 10 && random_below(2) == 0) {
                        held_action[n] = chariots[n].action = ACTION_MOVE_LEFT;
                        held_action_time[n] = 25;
                    } else {
                        chariots[n].action = ACTION_WHIP;
                        held_action[n] = 0;
                    }
                }
            } else {
                luck = random_below(100) - driver_skill[n];
                mistake = absolute(luck);
                switch (difficulty[1]) {
                case 0:
                    if (luck < 0)
                        switch (driver_temper[n]) {
                        case DRIVER_AGGRESSIVE:
                            driver_speed[n] = random_below(mistake) + speed;
                            driver_speed[n] -= mistake / 4;
                            break;
                        case DRIVER_STEADY:
                            driver_speed[n] = random_below(mistake) + speed;
                            driver_speed[n] -= mistake / 2;
                            break;
                        case DRIVER_CAUTIOUS:
                            driver_speed[n] = random_below(mistake) + speed;
                            driver_speed[n] -= mistake * 3 / 4;
                            break;
                        }
                    else
                        driver_speed[n] = speed;
                    break;
                case 1:
                    if (luck < 0)
                        switch (driver_temper[n]) {
                        case DRIVER_AGGRESSIVE:
                            driver_speed[n] = random_below(mistake) + speed;
                            driver_speed[n] -= mistake / 8;
                            break;
                        case DRIVER_STEADY:
                            driver_speed[n] = random_below(mistake) + speed;
                            driver_speed[n] -= mistake / 4;
                            break;
                        case DRIVER_CAUTIOUS:
                            driver_speed[n] = random_below(mistake) + speed;
                            driver_speed[n] -= mistake * 3 / 8;
                            break;
                        }
                    else
                        driver_speed[n] = speed;
                    if (random_below(3) == 0)
                        chariots[n].action = ACTION_MOVE_LEFT;
                    break;
                case 2:
                    driver_speed[n] = speed;
                    if (random_below(8) == 0)
                        chariots[n].action = ACTION_MOVE_LEFT;
                    break;
                case 3:
                    driver_speed[n] = speed;
                    if (random_below(4) == 0)
                        chariots[n].action = ACTION_MOVE_LEFT;
                    break;
                }
                if (driver_speed[n] < chariots[n].speed)
                    chariots[n].speed = driver_speed[n];
                chariots[n].speed = chariots[n].speed < 20 ? 20 : chariots[n].speed;
            }
        }
}

/* 4:dded - Attack the player's chariot if it is on the right: push against its wheels, or hit the
 * driver. */
int16_t driver_attack_right(uint16_t chariot)
{
    if ((chariot_contacts[1][0] & 15) == 3) {
        held_action[chariot] = chariots[chariot].action = 10;
        held_action_time[chariot] = 25;
        return -1;
    }
    if ((chariot_contacts[0][0] & 15) == 3) {
        chariots[chariot].action = 3;
        held_action[chariot] = 0;
        held_action_time[chariot] = 25;
        return -1;
    }
    return 0;
}

/* 4:de40 */
int16_t driver_attack_left(uint16_t chariot)
{
    if ((chariot_contacts[2][0] & 15) == 3) {
        held_action[chariot] = chariots[chariot].action = 9;
        held_action_time[chariot] = 25;
        return -1;
    }
    if ((chariot_contacts[3][0] & 15) == 3) {
        chariots[chariot].action = 2;
        held_action[chariot] = 0;
        held_action_time[chariot] = 25;
        return -1;
    }
    return 0;
}
