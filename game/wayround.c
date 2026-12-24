#include "game.h"

/* Not in the original. There, a charging unit goes straight for the nearest opponent, and waits if its own men stand in
 * both directions that lead there, sometimes for the rest of the battle. With "Improved AI" it looks then for the quickest
 * way around them, to a place from which it can attack anybody. It walks and turns by the same rules as before, and as
 * long as nobody is in the way, it does the same as in the original: the battles are no harder or easier. This is for
 * charging units of both sides; units that follow orders do as they are told. */

enum { SIZE = 48, FACINGS = 4, FARTHEST = 40, NEAR = 5, BEHIND_MEN = 3, BLOCKED = 0xff, UNKNOWN = 0xff };

typedef struct {
    uint8_t time;               /* rounds until the unit is there, UNKNOWN = no way yet */
    uint8_t facing, steps;      /* how the way begins: turn there, and go so many squares */
    bool turned, on_stretch;    /* the last thing was a turn; the way has not turned again since its beginning */
} Place;

static Place reached[SIZE][SIZE][FACINGS];
static int first_row, last_row, first_column, last_column;

static bool can_be_attacked(const BattleUnit *unit)
{
    return unit->strength > 0 && unit->condition < 3;
}

static void size_of(const BattleUnit *unit, int facing, int *rows, int *columns)
{
    bool along_columns = facing & 1;

    *rows = along_columns ? unit_front[unit->kind] : unit_depth[unit->kind];
    *columns = along_columns ? unit_depth[unit->kind] : unit_front[unit->kind];
}

/* How many rounds a unit loses there: none, or some behind men of its own side who are on their way, or BLOCKED */
static int trouble_at(uint16_t number, int row, int column, int facing)
{
    const BattleUnit *unit = &battle_units[number];
    int rows, columns, trouble = 0;

    size_of(unit, facing, &rows, &columns);
    if (row < 0 || row + rows > SIZE || column < 2 || column + columns > SIZE || column > 43)
        return BLOCKED;
    for (int r = row; r < row + rows; r++)
        for (int c = column; c < column + columns; c++) {
            uint8_t content = battle_map[r * SIZE + c];
            const BattleUnit *other = &battle_units[content];

            if (content == 0 || content == number)
                continue;
            if (content >= battle_unit_count || other->side != unit->side || (other->action != 1 && (other->action & 15) != 2))
                return BLOCKED;
            /* Those who are farther off have gone somewhere else until then. */
            if (absolute(r - unit->cell.row) + absolute(c - unit->cell.column) <= NEAR)
                trouble = BEHIND_MEN;
        }
    return trouble;
}

static bool can_attack_from(uint16_t number, int row, int column, int facing)
{
    const BattleUnit *unit = &battle_units[number];
    int depth = unit_depth[unit->kind];

    for (int i = 0; i < unit_front[unit->kind]; i++) {
        int r = facing == 0 ? row + depth : facing == 2 ? row - 1 : row + i;
        int c = facing == 1 ? column + depth : facing == 3 ? column - 1 : column + i;

        if (r >= 0 && r < SIZE && c >= 0 && c < SIZE) {
            uint8_t content = battle_map[r * SIZE + c];

            if (content && content < battle_unit_count && battle_units[content].side != unit->side && can_be_attacked(&battle_units[content]))
                return true;
        }
    }
    return false;
}

static void reach(int row, int column, int facing, Place there)
{
    Place *place = &reached[row][column][facing];

    if (there.time < place->time) {
        *place = there;
        first_row = min(first_row, row);
        last_row = max(last_row, row);
        first_column = min(first_column, column);
        last_column = max(last_column, column);
    }
}

static void go_on(uint16_t number, int row, int column, int facing)
{
    static const int8_t rows[FACINGS] = { 1, 0, -1, 0 }, columns[FACINGS] = { 0, 1, 0, -1 };
    Place there = reached[row][column][facing];
    int r = row + rows[facing], c = column + columns[facing], trouble = trouble_at(number, r, c, facing);

    if (trouble == BLOCKED)
        return;
    there.time += 1 + trouble;
    there.steps += there.on_stretch;
    there.turned = false;
    reach(r, c, facing, there);
}

/* The same as in battle_unit_turn: elephants, horses and commanders take a round for each quarter, and need the room. */
static void turn_to(uint16_t number, int row, int column, int facing, int wanted)
{
    int kind = battle_units[number].kind;
    Place there = reached[row][column][facing];

    if (kind == 2)
        there.time++;
    else
        for (int old = facing; old != wanted; old = facing) {
            facing = absolute(wanted - old) == 2 ? (wanted + old) / 2 : wanted;
            if (kind == 1 || kind == 3) {
                row += turn_rows[old][facing];
                column += turn_columns[old][facing];
            }
            if (trouble_at(number, row, column, facing) != 0)
                return;
            there.time++;
        }
    if (there.on_stretch && there.steps == 0)
        there.facing = (uint8_t)wanted;
    else
        there.on_stretch = false;
    there.turned = true;
    reach(row, column, wanted, there);
}

/* Whether men of its own side are right in front of a unit when it follows its first order. An order to go nowhere means the
 * same: they are in one direction, and the opponent is not in the other one at all. */
bool battle_unit_is_blocked(uint16_t number)
{
    BattleUnit *unit = &battle_units[number];
    uint8_t contents[2] = { 0 };

    if (!ai_is_improved())
        return false;
    if ((unit->orders[0] & 0x3f) == 0)
        return true;
    battle_unit_look(number, unit->orders[0] >> 6, contents);
    for (int i = 0; i < 2; i++)
        if (contents[i] && contents[i] != number && contents[i] < battle_unit_count && battle_units[contents[i]].side == unit->side)
            return true;
    return false;
}

/* Give a charging unit the order for the beginning of its way. False if there is no way, or only a very long one. */
bool battle_unit_find_way(uint16_t number)
{
    BattleUnit *unit = &battle_units[number];
    int row = unit->cell.row, column = unit->cell.column;

    if (!ai_is_improved() || row < 0 || row >= SIZE || column < 0 || column >= SIZE)
        return false;
    memset(reached, UNKNOWN, sizeof reached);
    first_row = last_row = row;
    first_column = last_column = column;
    reached[row][column][unit->facing] = (Place){ .facing = unit->facing, .on_stretch = true };
    for (int time = 0; time < FARTHEST; time++) {
        const int from_row = first_row, to_row = last_row, from_column = first_column, to_column = last_column;

        for (row = from_row; row <= to_row; row++)
            for (column = from_column; column <= to_column; column++)
                for (int facing = 0; facing < FACINGS; facing++) {
                    const Place *place = &reached[row][column][facing];

                    if (place->time != time)
                        continue;
                    if (can_attack_from(number, row, column, facing)) {
                        /* The last step, into the opponent, is what makes a unit fight. */
                        unit->orders[0] = (uint8_t)(place->facing << 6 | (place->steps + place->on_stretch));
                        unit->must_turn = place->facing == unit->facing ? 0 : -1;
                        return true;
                    }
                    go_on(number, row, column, facing);
                    if (!place->turned)
                        for (int wanted = 0; wanted < FACINGS; wanted++)
                            if (wanted != facing)
                                turn_to(number, row, column, facing, wanted);
                }
    }
    return false;
}
