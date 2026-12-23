#include "game.h"

static bool fears_elephants(uint16_t elephants, uint16_t other)
{
    if (bugs_are_fixed())
        return battle_units[other].kind != 3 && battle_fears_elephants[battle_units[other].side];
    return battle_fears_elephants[battle_units[elephants].side];
}

/* 2:b110 - A unit attacks every opponent right in front of it. Elephants trample their own side as
 * well, even while they flee. Units that have never met elephants should panic. But the original
 * looks at the side of the elephants instead of the side they attack, so it never happens. With
 * bugs_are_fixed it does, but not to a commander. */
void battle_unit_fight(uint16_t unit)
{
    uint8_t square, front, courage, facing;
    uint8_t contents[2];
    uint16_t other, panicked = 0;
    int16_t hostile, losses, left;

    if (battle_units[unit].strength && (battle_units[unit].kind == 1 || battle_units[unit].condition != 3) &&
        battle_units[unit].condition != 4) {
        front = unit_front[battle_units[unit].kind];
        battle_unit_look(unit, battle_units[unit].facing, contents);
        for (square = 0; square < front; square++) {
            other = contents[square];
            if ((uint8_t)other && (uint8_t)other != 0xff && (uint8_t)other != 0xfe) {
                hostile = 0;
                if (battle_units[other].side != battle_units[unit].side)
                    hostile = -1;
                if (battle_units[unit].kind == 1)
                    hostile = -1;
                if (hostile) {
                    battle_unit_set_action(unit, 3);
                    if (battle_units[unit].kind == 1 && fears_elephants(unit, other)) {
                        courage = subtract_floored(battle_unit_morale(other), 25, 0);
                        if (random_below(100) > courage) {
                            battle_units[other].condition = 3;
                            battle_unit_retreat(other);
                            panicked = other;
                        }
                    }
                    if (battle_units[other].action == 0 && battle_units[unit].condition < 3 &&
                        !(bugs_are_fixed() && other == panicked)) {     /* it flees, so it does not turn to them */
                        facing = (battle_units[unit].facing + 2) & 3;
                        if (facing != battle_units[other].facing) {
                            battle_units[other].must_turn = -1;
                            battle_units[other].orders[0] = facing << 6 | 1;
                        }
                    }
                    left = battle_strength_left[other];
                    if (battle_units[other].kind == 3) {
                        battle_units[other].strength--;
                        if (battle_units[other].strength == 0) {
                            battle_unit_set_action(other, 4);
                            battle_side_lose_courage(battle_units[other].side);
                            if (battle_units[other].side == 0)
                                commanders[battle_commander].status = 2;
                        }
                    } else {
                        if (battle_units[unit].kind == 3)
                            losses = 0;
                        else
                            losses = battle_attack_losses(&battle_units[unit], &battle_units[other]);
                        left -= losses;
                        if (left < 0)
                            left = 0;
                    }
                    battle_strength_left[other] = left;
                }
            }
        }
    }
}

/* 2:b349 - Losses that one unit causes with an attack: one throw of the dice for each full group of
 * attackers, and one more. Only elephants can get away without any. The easiest level helps the
 * Romans, the two hardest ones help their enemy. */
uint16_t battle_attack_losses(BattleUnit *attacker, BattleUnit *defender)
{
    uint8_t resistance;
    uint16_t losses = 0, throws, limit, number;

    resistance = attack_resistance[attacker->kind][defender->kind][(attacker->facing - defender->facing) & 3];
    switch (difficulty[0]) {
    case 0:
        if (defender->side == 0)
            resistance = resistance * 3 / 2;
        break;
    case 2:
        if (defender->side == 1)
            resistance = resistance * 5 / 4;
        break;
    case 3:
        if (defender->side == 1)
            resistance = resistance * 3 / 2;
        break;
    }
    limit = 64 / resistance;
    throws = attacker->strength / attack_strength_per_throw[attacker->kind] + 1;
    for (number = 0; number < throws; number++)
        losses += random_below(limit + 1);
    if (defender->kind != 1)
        losses = losses < 1 ? 1 : losses;
    return losses;
}

/* 2:b435 - Take over what is left of each unit after a round of fighting. Units with heavy losses
 * may flee, and elephants panic easily. */
void battle_apply_losses(void)
{
    uint16_t unit, morale;
    int16_t losses;

    for (unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].strength && battle_units[unit].kind != 3) {
            losses = battle_units[unit].strength - battle_strength_left[unit];
            if (losses * 16 > battle_units[unit].strength) {
                battle_units[unit].morale = (int8_t)(battle_units[unit].morale - losses / 2) < 0 ? 0 : (int8_t)(battle_units[unit].morale - losses / 2);
                if (battle_units[unit].morale < 50) {
                    morale = battle_unit_morale(unit);
                    if (random_below(100) > (uint16_t)(morale * 2)) {
                        battle_units[unit].condition = 3;
                        battle_unit_retreat(unit);
                    }
                }
            } else if (battle_units[unit].kind == 1 && losses && random_below(100) > 75) {
                battle_units[unit].condition = 3;
                battle_unit_retreat(unit);
            }
            battle_units[unit].strength = battle_strength_left[unit];
            if (battle_units[unit].strength == 0)
                battle_unit_set_action(unit, 4);
        }
}

/* 2:b515 - The commander of a side has fallen: every unit loses courage and may flee. */
void battle_side_lose_courage(uint8_t side)
{
    uint16_t unit;

    for (unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].side == side && battle_units[unit].condition != 4) {
            battle_units[unit].morale = subtract_floored(battle_units[unit].morale, 15, 0);
            if (battle_units[unit].morale < (int8_t)random_below(100)) {
                battle_units[unit].condition = 3;
                battle_unit_retreat(unit);
            }
        }
}

/* 2:b57c - From round 16 on, an enemy unit may leave the formation and charge. Few units on the
 * field, high morale and high discipline all make this less likely. charge_limits is a row of 4
 * morale steps for each army size of 1-4, 5-8, 9-12 and 13 units; the last row has one more entry
 * for morale 100 and above. */
void battle_unit_lose_patience(uint16_t unit, uint16_t round)
{
    uint16_t units = 0, number;
    uint8_t limit;

    if (round > 15) {
        for (number = 1; number < battle_unit_count; number++)
            if (battle_units[number].condition != 4)
                units++;
        units = units > 13 ? 13 : units;
        if (battle_units[unit].condition == 1) {
            limit = charge_limits[((units - 1) & 0xfffc) + battle_units[unit].morale / 25];
            if (random_below(100) > (uint16_t)(enemy_army.discipline - limit))
                battle_units[unit].condition = 2;
        }
    }
}

/* 2:b7ee - Morale including the commander's influence: his leadership, minus one for every square
 * between him and the unit. */
uint8_t battle_unit_morale(uint16_t unit)
{
    uint8_t morale;
    int16_t rows, columns;

    morale = battle_units[unit].morale;
    if (commanders[battle_commander].status == 0 && battle_units[unit].side == 0) {
        rows = absolute(battle_units[battle_commander_unit].cell.row - battle_units[unit].cell.row);
        columns = absolute(battle_units[battle_commander_unit].cell.column - battle_units[unit].cell.column);
        return max(commanders[battle_commander].leadership - columns - rows, 0) + morale;
    }
    return morale;
}

/* 2:b955 - Nothing stops a unit from falling. */
void battle_unit_set_action(uint16_t unit, uint8_t action)
{
    if (battle_units[unit].next_action != 4)
        battle_units[unit].next_action = action;
}

/* 2:c555 - Give all units of a side the orders of a battle plan. A unit's first order holds its
 * place in the formation until then. The table is made for the Romans; the enemy does the same in
 * the opposite direction. */
void battle_side_give_orders(uint8_t side, BattlePlan *plan)
{
    uint8_t facing, distance, place, order;
    uint16_t unit, number;

    for (unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].side == side) {
            place = battle_units[unit].orders[0];
            battle_units[unit].orders[0] = 0x80;
            if (place == 0xfe)
                battle_units[unit].orders[0] = 0x4b;
            else
                for (number = 0; number < 3; number++)
                    if (plan->orders[number] != 0xffff) {
                        order = battle_plan_orders[place + plan->orders[number]];
                        facing = order >> 6;
                        distance = order & 0x3f;
                        if (battle_units[unit].side == 1)
                            facing = (facing + 2) & 3;
                        battle_units[unit].orders[number] = facing << 6 | distance;
                    } else
                        battle_units[unit].orders[number] = 0x80;
            battle_units[unit].condition = 1;
        }
}

/* 2:c61c - Set up `count` men, or elephants, in units of `unit_size`. */
void battle_units_add(int16_t count, int16_t unit_size, uint8_t kind, uint8_t facing, uint8_t side, uint8_t morale)
{
    uint16_t number;

    while (count > 0) {
        battle_units[battle_next_unit].side = side;
        battle_units[battle_next_unit].kind = kind;
        battle_units[battle_next_unit].facing = facing;
        battle_units[battle_next_unit].must_turn = -1;
        battle_units[battle_next_unit].strength = unit_size > count ? count : unit_size;
        count -= unit_size;
        battle_units[battle_next_unit].morale = morale;
        battle_units[battle_next_unit].condition = 0;
        battle_units[battle_next_unit].step = 0;
        battle_units[battle_next_unit].animation = unit_first_animation[kind][side];
        battle_units[battle_next_unit].action = 0;
        battle_units[battle_next_unit].next_action = 0;
        for (number = 0; number < 3; number++)
            battle_units[battle_next_unit].orders[number] = 0x80;
        battle_next_unit++;
    }
}

/* 2:cc1e - Order that brings a unit closer to a square: straight along the longer side, for the
 * length of that side. */
uint8_t battle_order_towards(uint16_t unit, uint8_t row, uint8_t column)
{
    uint8_t facing, distance;
    int16_t rows, columns, row_distance, column_distance;

    facing = 0;
    rows = battle_units[unit].cell.row - row;
    columns = battle_units[unit].cell.column - column;
    row_distance = absolute(rows);
    column_distance = absolute(columns);
    distance = column_distance < row_distance ? row_distance : column_distance;
    if (distance) {
        if (column_distance <= row_distance) {
            facing = 2;
            if (row_distance != rows)
                facing = 0;
        } else {
            facing = 3;
            if (column_distance != columns)
                facing = 1;
        }
    }
    return facing << 6 | distance;
}

/* 2:d0be - Order a unit back to its own edge of the battlefield. */
void battle_unit_retreat(uint16_t unit)
{
    uint8_t facing, distance;

    if (battle_units[unit].condition != 4) {
        if (battle_units[unit].side == 1) {
            facing = 3;
            distance = battle_units[unit].cell.column;
        } else {
            facing = 1;
            distance = 44 - battle_units[unit].cell.column;
        }
        battle_units[unit].orders[0] = facing << 6 | distance;
        if (battle_units[unit].facing != facing)
            battle_units[unit].must_turn = -1;
    }
}

/* 2:d8dd - Can the commander's voice reach the unit? */
int16_t battle_unit_hears_commander(uint16_t unit)
{
    uint16_t row, column, distance;

    if (commanders[battle_commander].status == 0) {
        column = battle_units[unit].cell.column;
        row = battle_units[unit].cell.row;
        distance = (uint32_t)(battle_units[battle_commander_unit].cell.column - column) * (battle_units[battle_commander_unit].cell.column - column);
        distance += (uint32_t)(battle_units[battle_commander_unit].cell.row - row) * (battle_units[battle_commander_unit].cell.row - row);
        if ((uint16_t)commanders[battle_commander].voice_range * commanders[battle_commander].voice_range >= distance)
            return -1;
    }
    return 0;
}

/* 2:d9a8 - Which command has the player chosen, with a key or a click on a button? Without a mouse
 * the pointer is moved with the keyboard, so its position counts. */
uint16_t battle_command(void)
{
    uint16_t button;

    switch (to_upper(last_key)) {
    case 'S':
        return 0;
    case 'D':
        return 1;
    case 'M':
        return 2;
    case 'R':
        return 3;
    }
    if ((mouse_present && mouse_button) || mouse_present == 0)
        for (button = 0; button < 4; button++)
            if (rect_contains(mouse_position.x, mouse_position.y, &battle_buttons[button]))
                return button;
    return 4;
}

/* 2:e5e8 - Count the rounds in which one side has nobody left who can fight; the battle ends after
 * 30 of them. A commander alone does not count. */
int16_t battle_is_over(void)
{
    int16_t enemies = 0, romans = 0;
    uint16_t unit;

    for (unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].strength && battle_units[unit].kind != 3 && battle_units[unit].condition != 4 &&
            battle_units[unit].condition != 3) {
            if (battle_units[unit].side == 0)
                romans = -1;
            if (battle_units[unit].side == 1)
                enemies = -1;
        }
    if (enemies == 0 || romans == 0) {
        battle_quiet_rounds++;
        if (battle_quiet_rounds > 30)
            return -1;
    }
    return 0;
}
