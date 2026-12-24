#include "game.h"

/* 2:b613 - Give a unit the order to go for its nearest opponent: half of the way, first along the
 * longer side. If its own men are in the way it starts with the other side. The original forgets
 * that distances can be negative, so it often starts with the shorter side, unless bugs_are_fixed.
 * With ai_is_improved it goes around its own men; only if there is no way does it do the same as here. */
void battle_unit_charge(uint16_t unit)
{
    uint8_t first, second, half_rows, half_columns, row_facing, column_facing;
    uint8_t contents[2] = { 0 };        /* a unit of one square only sets the first; the original has anything in the second */
    uint16_t distance, target = 0, shortest = 0xffff, other, row, column, number;
    int16_t rows, columns;

    for (other = 1; other < battle_unit_count; other++)
        if (battle_units[other].side != battle_units[unit].side && battle_units[other].condition != 4 &&
            battle_units[other].condition != 3) {
            column = battle_units[other].cell.column;
            distance = (uint32_t)(battle_units[unit].cell.column - column) * (battle_units[unit].cell.column - column);
            row = battle_units[other].cell.row;
            distance += (uint32_t)(battle_units[unit].cell.row - row) * (battle_units[unit].cell.row - row);
            if (distance < shortest || (distance == shortest && battle_units[other].kind == 3)) {
                target = other;
                shortest = distance;
            }
        }
    if (target) {
        rows = battle_units[unit].cell.row - battle_units[target].cell.row;
        columns = battle_units[unit].cell.column - battle_units[target].cell.column;
        half_rows = (absolute(rows) + 1) / 2;
        half_columns = (absolute(columns) + 1) / 2;
        row_facing = 0;
        if (rows > 0)
            row_facing = 2;
        column_facing = 1;
        if (columns > 0)
            column_facing = 3;
        first = row_facing << 6 | half_rows;
        second = half_columns | column_facing << 6;
        if (bugs_are_fixed() ? absolute(columns) > absolute(rows) : columns > rows) {
            first ^= second;
            second ^= first;
            first ^= second;
        }
        if (first & 0x3f) {
            battle_units[unit].orders[0] = first;
            battle_unit_look(unit, first >> 6, contents);
            for (number = 0; number < 2; number++)
                /* The edge of the battlefield is no unit. The original looks behind the last one for it. */
                if (contents[number] && contents[number] < battle_unit_count &&
                    battle_units[unit].side == battle_units[contents[number]].side)
                    battle_units[unit].orders[0] = second;
        } else
            battle_units[unit].orders[0] = second;
        battle_units[unit].must_turn = -1;
        if (battle_unit_is_blocked(unit))
            battle_unit_find_way(unit);
    } else
        battle_units[unit].orders[0] = 0x80;
}

/* 2:c322 - Put an army on the battlefield. Each unit remembers its place in its first order until
 * the battle plan is known (see battle_side_give_orders). The original goes one place too far. With
 * more than 17 units, it takes the origin of the Romans for another place, and that one is beyond
 * the edge of the battlefield. */
void battle_side_form_up(uint8_t facing, uint8_t side, uint8_t formation)
{
    uint8_t kind, place;
    uint16_t unit, next, number;
    int16_t placed;
    BattleCell *places;
    BattleCell origin;

    next = 0;
    places = formations[formation]->places;
    origin = formations[formation]->origins[side];
    if (side == 1) {
        unit = 0;
        for (number = 1; number < battle_unit_count; number++)
            if (battle_units[number].kind == 1) {
                battle_units[number].cell.row = elephant_rows[formation][unit];
                battle_units[number].cell.column = elephant_columns[formation];
                battle_unit_put(number);
                battle_units[number].orders[0] = 0xfe;
                unit++;
            }
    }
    unit = 1;
    for (number = 0; number < 4; number++) {
        if (unit > battle_unit_count)
            break;
        for (; unit < battle_unit_count; unit++)
            if (battle_units[unit].side == side && battle_units[unit].kind == 0 && battle_units[unit].cell.row == 0 &&
                battle_units[unit].cell.column == 0) {
                battle_cell_place(&battle_units[unit].cell, facing, &places[formations[formation]->cavalry_places[number]], &origin);
                if (side == 1) {
                    battle_units[unit].cell.row--;
                    battle_units[unit].cell.column--;
                }
                battle_units[unit].orders[0] = formations[formation]->cavalry_places[number];
                battle_unit_put(unit);
                unit++;
                break;
            }
    }
    for (number = 1; number < battle_unit_count; number++)
        if (battle_units[number].side == side && battle_units[number].orders[0] == 0x80) {
            placed = 0;
            while (placed == 0) {
                kind = battle_units[number].kind;
                if (next > 17)
                    break;
                if (kind == 3) {
                    place = 16;
                    placed = -1;
                } else {
                    place = next;
                    next++;
                }
                battle_cell_place(&battle_units[number].cell, facing, &places[place], &origin);
                if (side == 1) {
                    battle_units[number].cell.row += 1 - unit_front[kind];
                    if (kind != 2)
                        battle_units[number].cell.column--;
                }
                if (battle_unit_obstacle(&battle_units[number], number) == 0)
                    placed = -1;
            }
            if (placed) {
                battle_units[number].orders[0] = place;
                battle_unit_put(number);
            }
        }
}

/* 2:ccac - Turn a unit to where its first order leads. Infantry does it at once. */
void battle_unit_turn(uint16_t unit)
{
    uint8_t old, wanted;
    BattleCell cell;

    if ((battle_units[unit].orders[0] & 0x3f) == 0)
        battle_units[unit].must_turn = 0;
    else {
        battle_unit_lift(unit);
        old = battle_units[unit].facing;
        wanted = (int8_t)battle_units[unit].orders[0] >> 6 & 3;
        if (wanted != old)
            if (battle_units[unit].kind != 2) {
                wanted = (int8_t)battle_units[unit].orders[0] >> 6 & 3;       /* a second time, as in the original */
                battle_units[unit].facing = absolute(wanted - old) == 2 ? (wanted + old) / 2 : wanted;
                cell = battle_units[unit].cell;
                if (battle_units[unit].kind == 1 || battle_units[unit].kind == 3) {
                    battle_units[unit].cell.row += turn_rows[old][battle_units[unit].facing];
                    battle_units[unit].cell.column += turn_columns[old][battle_units[unit].facing];
                }
                if (battle_unit_obstacle(&battle_units[unit], unit) == 0xff) {
                    battle_units[unit].cell = cell;
                    battle_units[unit].facing = old;
                    battle_unit_set_action(unit, 0);
                    if (battle_units[unit].condition == 2)
                        battle_unit_find_way(unit);     /* another one, if there is no room to turn; not in the original */
                } else {
                    if (battle_units[unit].facing == wanted)
                        battle_units[unit].must_turn = 0;
                    battle_unit_set_action(unit, old << 4 | 2);
                }
            } else {
                battle_units[unit].must_turn = 0;
                battle_units[unit].facing = wanted;
                battle_unit_set_action(unit, 0);
            }
        else
            battle_units[unit].must_turn = 0;
        battle_unit_put(unit);
    }
}

/* 2:cdf7 - A unit follows its first order for one square. Returns false if it stays where it is and
 * can fight. Units that reach either end of the battlefield are gone. */
int16_t battle_unit_march(uint16_t unit)
{
    uint8_t distance, facing;
    uint8_t contents[2] = { 0 };        /* see battle_unit_charge */
    BattleCell cell;
    uint16_t number;
    int16_t moved = 0, alone;

    if (battle_units[unit].strength && battle_units[unit].condition != 4 && battle_units[unit].action != 4 &&
        (battle_units[unit].action & 15) != 2) {
        distance = battle_units[unit].orders[0] & 0x3f;
        if (battle_units[unit].orders[0] != 0x80 && distance) {
            cell = battle_units[unit].cell;
            battle_unit_lift(unit);
            facing = (int8_t)battle_units[unit].orders[0] >> 6 & 3;
            switch (facing) {
            case 0:
                battle_units[unit].cell.row++;
                break;
            case 1:
                battle_units[unit].cell.column++;
                break;
            case 2:
                battle_units[unit].cell.row--;
                break;
            case 3:
                battle_units[unit].cell.column--;
                break;
            }
            distance--;
            battle_unit_set_action(unit, 1);
            if (battle_units[unit].condition == 3 && battle_units[unit].kind != 1) {
                if (battle_unit_opponent(&battle_units[unit]) == 0xff) {
                    distance++;
                    battle_units[unit].cell = cell;
                    battle_unit_set_action(unit, 0);
                } else
                    moved = -1;
            } else if (battle_unit_obstacle(&battle_units[unit], unit) == 0xff) {
                distance++;
                battle_units[unit].cell = cell;
                battle_unit_look(unit, battle_units[unit].facing, contents);
                alone = -1;
                for (number = 0; number < 2; number++)
                    if (contents[number] && (contents[number] >= battle_unit_count ||
                                             battle_units[unit].side != battle_units[contents[number]].side))
                        alone = 0;
                if (alone && battle_units[unit].condition == 2) {
                    battle_unit_set_action(unit, 0);
                    battle_units[unit].orders[0] = 0x80;
                    battle_unit_charge(unit);
                    facing = (int8_t)battle_units[unit].orders[0] >> 6 & 3;
                    distance = battle_units[unit].orders[0] & 0x3f;
                } else
                    battle_unit_set_action(unit, 0);
            } else
                moved = -1;
            if (distance == 0) {
                battle_units[unit].must_turn = -1;
                if (battle_units[unit].condition == 2) {
                    battle_unit_charge(unit);
                    moved = -1;
                } else {
                    battle_units[unit].orders[0] = battle_units[unit].orders[1];
                    battle_units[unit].orders[1] = battle_units[unit].orders[2];
                    battle_units[unit].orders[2] = 0x80;
                }
            } else
                battle_units[unit].orders[0] = facing << 6 | distance;
            battle_unit_put(unit);
            if (battle_units[unit].cell.column == 1 || battle_units[unit].cell.column == 44) {
                battle_units[unit].condition = 4;
                battle_unit_lift(unit);
            }
            battle_side_moved[battle_units[unit].side] = moved;
            return moved;
        }
        if (battle_units[unit].condition == 2) {
            battle_unit_charge(unit);
            return -1;
        }
    }
    return 0;
}

/* 2:d042 - Elephants in panic run straight on for two squares, or sometimes in any other direction. */
void battle_unit_run_wild(uint16_t unit)
{
    uint8_t before;
    uint16_t facing;

    if (battle_units[unit].strength) {
        before = battle_units[unit].facing;
        battle_unit_lift(unit);
        if (random_below(3) == 0)
            facing = random_below(4);
        else
            facing = before;
        if (before != facing)
            battle_units[unit].must_turn = -1;
        battle_units[unit].orders[1] = facing << 6 | 2;
        battle_unit_put(unit);
    }
}
