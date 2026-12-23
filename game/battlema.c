#include "game.h"

/* 2:c14e - Close off one square. Positions outside the map are ignored. */
void battle_map_block(int16_t row, int16_t column)
{
    uint8_t *line;

    if (row >= 0 && row < 48 && column >= 0 && column < 48) {
        line = battle_map + row * 48;
        line[column] = 0xfe;
    }
}

/* 2:c745 - Position of a unit in a formation. Formations are stored for an army with facing 2; any
 * other facing uses them mirrored through the origin. */
void battle_cell_place(BattleCell *result, uint8_t side, BattleCell *offset, BattleCell *base)
{
    *result = *base;
    if (side == 2) {
        result->row += offset->row;
        result->column += offset->column;
    } else {
        result->row -= offset->row;
        result->column -= offset->column;
    }
}

/* 2:c782 - The opposite of battle_cell_to_screen. */
void battle_cell_from_screen(Point *screen, BattleCell *cell)
{
    int16_t x, y, row, column;

    y = (screen->y - 2) * 2;
    x = screen->x - 4;
    row = (y + x) / 16;
    column = y - x;
    if (column < 0)
        column -= 15;
    cell->row = row;
    column = column / 16 + 20;
    cell->column = column;
}

/* 2:c7e0 - The battlefield is drawn at an angle: moving down a row goes right and down on the
 * screen, moving along a column goes left and down. */
void battle_cell_to_screen(BattleCell *cell, Point *screen)
{
    int16_t row = cell->row, column = cell->column;

    screen->x = (row - column) * 8 + 164;
    screen->y = (row + column) * 4 - 74;
}

/* 2:c817 - Is something other than unit `number` in the squares that `unit` covers? Returns
 * BATTLE_MAP_EMPTY if not, else BATTLE_CELL_BLOCKED for the edge of the battlefield or
 * BATTLE_CELL_OTHER for a unit, whichever is found last. */
uint8_t battle_unit_obstacle(BattleUnit *unit, uint16_t number)
{
    uint8_t column, content, columns, rows, row, obstacle;

    obstacle = 0;
    columns = unit_front[unit->kind];
    rows = unit_depth[unit->kind];
    if (unit->facing == 3 || unit->facing == 1) {
        columns ^= rows;
        rows ^= columns;
        columns ^= rows;
    }
    for (row = 0; row < rows; row++)
        for (column = 0; column < columns; column++) {
            content = battle_map[(uint8_t)(unit->cell.row + row) * 48 + (uint8_t)(unit->cell.column + column)];
            if (content == 0xfe)
                obstacle = content;
            else if (content && content != number)
                obstacle = 0xff;
        }
    return obstacle;
}

/* 2:c8c0 - The same, but units of its own side do not count. */
uint8_t battle_unit_opponent(BattleUnit *unit)
{
    uint8_t column, content, columns, rows, row, side;
    int8_t obstacle;

    obstacle = 0;
    columns = unit_front[unit->kind];
    rows = unit_depth[unit->kind];
    if (unit->facing == 3 || unit->facing == 1) {
        columns ^= rows;
        rows ^= columns;
        columns ^= rows;
    }
    side = unit->side;
    for (row = 0; row < rows; row++)
        for (column = 0; column < columns; column++) {
            content = battle_map[(uint8_t)(unit->cell.row + row) * 48 + (uint8_t)(unit->cell.column + column)];
            if (content == 0xfe)
                obstacle = content;
            else if (content && battle_units[content].side != side)
                obstacle = 0xff;
        }
    return obstacle;
}

/* 2:c978 - What is on the squares right in front of a unit when it looks in some direction?
 * `contents` gets one entry for each square of its front. */
void battle_unit_look(uint16_t unit, uint8_t facing, uint8_t *contents)
{
    uint8_t front, row, column, depth;
    uint16_t number;

    front = unit_front[battle_units[unit].kind];
    depth = unit_depth[battle_units[unit].kind];
    row = battle_units[unit].cell.row;
    column = battle_units[unit].cell.column;
    switch (facing) {
    case 0:
        for (number = 0; number < front; number++)
            contents[number] = battle_map[(uint16_t)(row + depth) * 48 + column + number];
        break;
    case 1:
        for (number = 0; number < front; number++)
            contents[number] = battle_map[row * 48 + column + depth + number * 48];
        break;
    case 2:
        for (number = 0; number < front; number++)
            contents[number] = battle_map[48 * row + column + number - 48];
        break;
    case 3:
        for (number = 0; number < front; number++)
            contents[number] = battle_map[row * 48 + column + number * 48 - 1];
        break;
    }
}

/* 2:ca85 - Put a unit on the map, on the squares that are free. A unit that touches the edge of the
 * battlefield has left it. */
void battle_unit_put(uint16_t unit)
{
    uint8_t column, place_row, place_column, rows, columns, row;

    if (battle_units[unit].condition != 4) {
        rows = unit_front[battle_units[unit].kind];
        columns = unit_depth[battle_units[unit].kind];
        if (battle_units[unit].facing == 2 || battle_units[unit].facing == 0) {
            rows ^= columns;
            columns ^= rows;
            rows ^= columns;
        }
        for (row = 0; row < rows; row++)
            for (column = 0; column < columns; column++) {
                place_row = battle_units[(uint16_t)unit].cell.row + row;
                place_column = battle_units[unit].cell.column + column;
                if (battle_map[place_row * 48 + place_column] == 0)
                    battle_map[place_row * 48 + place_column] = unit;
                if (battle_map[place_row * 48 + place_column] == 0xfe) {
                    battle_units[unit].condition = 4;
                    battle_unit_lift(unit);
                    return;
                }
            }
    }
}

/* 2:cb6c - Take a unit off the map. */
void battle_unit_lift(uint16_t unit)
{
    uint8_t column, place_row, place_column, rows, columns, row;

    rows = unit_front[battle_units[unit].kind];
    columns = unit_depth[battle_units[unit].kind];
    if (battle_units[unit].facing == 2 || battle_units[unit].facing == 0) {
        rows ^= columns;
        columns ^= rows;
        rows ^= columns;
    }
    for (row = 0; row < rows; row++)
        for (column = 0; column < columns; column++) {
            place_row = battle_units[unit].cell.row + row;
            place_column = battle_units[unit].cell.column + column;
            if (battle_map[place_row * 48 + place_column] == (uint8_t)unit)
                battle_map[place_row * 48 + place_column] = 0;
        }
}

/* 2:d30d - Unit on or next to a square, for clicks that just miss. If there is none, the result is
 * what the last square contains: BATTLE_MAP_EMPTY or one of the BATTLE_CELL_ values. */
uint8_t battle_unit_near(BattleCell *cell)
{
    uint16_t step;
    uint8_t content;

    for (step = 0; step < 12; step++) {
        content = battle_map[(near_steps[step].row + cell->row) * 48 + cell->column + near_steps[step].column];
        if (content != 0 && content != 0xff && content != 0xfe)
            break;
    }
    return content;
}

/* 2:dc1b - Middle of a unit on the screen. `cell` is its first square. */
void battle_unit_center(uint8_t kind, uint8_t facing, BattleCell *cell, Point *center)
{
    uint8_t rows, columns;
    BattleCell corner;
    Point first, second;

    rows = unit_front[kind];
    columns = unit_depth[kind];
    if (facing == 2 || facing == 0) {
        rows ^= columns;
        columns ^= rows;
        rows ^= columns;
    }
    corner = *cell;
    battle_cell_to_screen(&corner, &first);
    corner.row += rows;
    corner.column += columns;
    battle_cell_to_screen(&corner, &second);
    center->x = (second.x + first.x) / 2;
    center->y = (second.y + first.y - 8) / 2;
}
