#include "game.h"

/* 2:d1c8 - Wait for a command of the player and carry it out. Returns true if the battle goes on
 * after that, also with Escape, and false if the player can give more commands. */
int16_t battle_orders_take(void)
{
    uint8_t facing;
    uint16_t result;
    uint16_t ready;
    uint16_t unit;

    ready = result = 0;
    mouse_poll();
    if (!unit_box_stays())
        screen_show_area(0, 0, 319, 199);
    battle_draw_buttons();
    cursor_show();
    help_open(NULL);
    while (ready == 0)
        if (click_wait() == 0) {
        if (last_key == 27) {
            help_close();
            unit_box_close();
            last_key = 0;
            return -1;
        }
        last_key = to_upper(last_key);
        if (last_key == 'M' || last_key == 'R' || last_key == 'D' || last_key == 'S')
            ready = -1;
    } else {
        last_key = 0;
        ready = -1;
    }
    help_close();
    unit_box_close();
    switch (battle_command()) {
    default:
        battle_orders_change();
        break;
    case 0:
        battle_orders_show();
        break;
    case 2:
        strcpy(file_buffer, battle_button_names[4]);
        strcat(file_buffer, battle_button_names[5]);
        message_show(file_buffer);
        for (unit = 1; unit < battle_unit_count; unit++)
            if (battle_units[unit].side == 0) {
                if (battle_units[unit].condition == 2) {
                    facing = battle_units[unit].orders[0] >> 6;
                    battle_units[unit].orders[0] = facing << 6;
                    battle_units[unit].condition = 1;
                }
                if (battle_units[unit].condition == 1) {
                    if (battle_units[unit].kind != 3) {
                        battle_units[unit].condition = 2;
                        battle_unit_charge(unit);
                    } else {
                        facing = battle_units[unit].orders[0] >> 6;
                        battle_units[unit].orders[0] = facing << 6;
                    }
                }
            }
        result = -1;
        break;
    case 3:
        message_show("Run Away!\nRun Away!");
        for (unit = 1; unit < battle_unit_count; unit++) {
            if (battle_units[unit].side != 0 || battle_units[unit].condition == 4)
                continue;
            if (battle_units[unit].condition == 2)
                battle_units[unit].condition = 1;
            battle_unit_retreat(unit);
        }
        result = -1;
        break;
    case 1:
        result = -1;
        break;
    }
    click_end();
    return result;
}

/* 2:d36a - Show what is known about the unit at the pointer. For a Roman one the player also sees
 * the orders and can change them, unless it flees or does not hear the commander. The box about an
 * enemy stays on the screen until battle_orders_take starts again. */
int16_t battle_orders_change(void)
{
    uint8_t key, unit, step, typed, content, facing, distance;
    BattleCell square, next;
    int16_t ready = 0, hears, done, changed;
    uint16_t number;

    battle_cell_from_screen(&mouse_position, &square);
    unit = battle_map[square.row * 48 + square.column];
    if (unit == 0)
        unit = battle_unit_near(&square);
    if (unit && unit != 0xff && unit != 0xfe) {
        if (battle_units[unit].side) {
            battle_draw_unit_info(unit);
            unit_box_keep();
            if (mouse_present)
                click_end();
            else
                last_key = key_wait();
        } else {
            screen_save_area(0, 0, 319, 199);
            battle_draw_unit_info(unit);
            battle_draw_orders(unit);
            hears = battle_unit_hears_commander(unit);
            click_end();
            if (battle_units[unit].condition == 3 || !hears)
                unit_box_keep();
            if (battle_units[unit].condition != 3 && hears) {
                last_key = 0;
                if (mouse_present == 0) {
                    square = battle_units[unit].cell;
                    content = unit;
                } else {
                    while (ready == 0)
                        if (click_wait() == 0) {
                            if (last_key == 27) {
                                last_key = 0;
                                return -1;
                            }
                            last_key = to_upper(last_key);
                            if (last_key == 'M' || last_key == 'R' || last_key == 'D' || last_key == 'S')
                                ready = -1;
                        } else {
                            last_key = 0;
                            ready = -1;
                        }
                    battle_cell_from_screen(&mouse_position, &square);
                    content = battle_map[square.row * 48 + square.column];
                    if (content != unit)
                        content = battle_unit_near(&square);
                }
                facing = (int8_t)battle_units[unit].orders[0] >> 6 & 3;
                distance = battle_units[unit].orders[0] & 0x3f;
                if (distance)
                    distance = 1;
                step = facing << 6 | distance;
                if (content == unit && last_key == 0) {
                    changed = 0;
                    if (mouse_present == 0) {
                        done = 0;
                        while (done == 0) {
                            next = square;
                            key = 0;
                            timer0_start();
                            while (timer0_elapsed() < 9) {
                                typed = key_poll();
                                if (typed)
                                    key = to_upper(typed);
                            }
                            switch (key) {
                            default:
                                if (typed == 0) {
                                    switch (arrows_held) {
                                    case 1:
                                    case 5:
                                        next.row++;
                                        break;
                                    case 2:
                                    case 10:
                                        next.row--;
                                        break;
                                    case 4:
                                    case 6:
                                        next.column++;
                                        break;
                                    case 8:
                                    case 9:
                                        next.column--;
                                        break;
                                    }
                                    if (next.row != square.row || next.column != square.column) {
                                        changed = -1;
                                        screen_show_area(0, 0, 319, 199);
                                        battle_units[unit].orders[0] = battle_order_towards(unit, next.row, next.column);
                                        battle_units[unit].orders[1] = 0x80;
                                        battle_units[unit].orders[2] = 0x80;
                                        battle_draw_orders(unit);
                                        square = next;
                                    }
                                }
                                break;
                            case ' ':
                                square = next = battle_units[unit].cell;
                                screen_show_area(0, 0, 319, 199);
                                for (number = 0; number < 3; number++)
                                    battle_units[unit].orders[number] = 0x80;
                                battle_draw_orders(unit);
                                break;
                            case 'M':
                                screen_show_area(0, 0, 319, 199);
                                battle_unit_order_charge(unit, step);
                                done = -1;
                                break;
                            case 13:
                            case 16:
                            case 27:
                            case '+':
                                done = -1;
                                break;
                            case 'R':
                                screen_show_area(0, 0, 319, 199);
                                battle_unit_order_retreat(unit, step);
                                done = -1;
                                break;
                            }
                        }
                    } else
                        while (mouse_button) {
                            mouse_poll();
                            cursor_move(mouse_position.x, mouse_position.y);
                            battle_cell_from_screen(&mouse_position, &next);
                            if (next.row != square.row || next.column != square.column) {
                                changed = -1;
                                screen_show_area(0, 0, 319, 199);
                                battle_units[unit].orders[0] = battle_order_towards(unit, next.row, next.column);
                                battle_units[unit].orders[1] = 0x80;
                                battle_units[unit].orders[2] = 0x80;
                                battle_draw_orders(unit);
                                square = next;
                            }
                        }
                    if (changed) {
                        battle_units[unit].must_turn = -1;
                        battle_units[unit].condition = 1;
                    }
                    screen_show_area(0, 0, 319, 199);
                } else {
                    screen_show_area(0, 0, 319, 199);
                    done = -1;
                    switch (battle_command()) {
                    case 2:
                        battle_unit_order_charge(unit, step);
                        break;
                    case 3:
                        battle_unit_order_retreat(unit, step);
                        break;
                    }
                    return done;
                }
            } else {
                if (mouse_present)
                    click_end();
                else
                    last_key = key_wait();
                if (!unit_box_stays())
                    screen_show_area(0, 0, 319, 199);
                return -1;
            }
        }
        done = -1;
    }
    return done;
}

/* 2:d7ac - Order one unit to retreat. If it is on its way, `step` comes first: the one square that
 * it still goes in the old direction. */
void battle_unit_order_retreat(uint16_t unit, uint8_t step)
{
    uint8_t distance;

    distance = battle_units[unit].orders[0] & 0x3f;
    message_show("Run Away!");
    if (battle_units[unit].condition != 4) {
        if (battle_units[unit].condition == 2)
            battle_units[unit].condition = 1;
        battle_unit_retreat(unit);
        if (distance) {
            battle_units[unit].orders[1] = battle_units[unit].orders[0];
            battle_units[unit].orders[0] = step;
        }
    }
}

/* 2:d818 - Order one unit to charge, with the same `step` before. The commander does not do it. */
void battle_unit_order_charge(uint16_t unit, uint8_t step)
{
    uint8_t distance;
    uint8_t facing;

    if (battle_units[unit].kind != 3) {
        distance = battle_units[unit].orders[0] & 0x3f;
        strcpy(file_buffer, battle_button_names[4]);
        strcat(file_buffer, cohort_name);
        strcat(file_buffer, " ");
        strcat(file_buffer, roman_numeral(unit));
        message_show(file_buffer);
        if (battle_units[unit].condition == 2) {
            facing = battle_units[unit].orders[0] >> 6;
            battle_units[unit].orders[0] = facing << 6;
            battle_units[unit].condition = 1;
        }
        if (battle_units[unit].condition == 1) {
            battle_units[unit].condition = 2;
            battle_unit_charge(unit);
            if (distance) {
                battle_units[unit].orders[1] = battle_units[unit].orders[0];
                battle_units[unit].orders[0] = step;
                if (ai_is_improved())
                    battle_units[unit].must_turn = -1;  /* the way that it has found may not begin like this step */
            }
        }
    }
}

/* 2:da1f - Show the orders of all Roman units until the player clicks or presses a key. */
void battle_orders_show(void)
{
    uint16_t unit;

    screen_save_area(0, 0, 319, 199);
    for (unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].side == 0)
            battle_draw_orders(unit);
    confirm_wait();
    screen_show_area(0, 0, 319, 199);
}
