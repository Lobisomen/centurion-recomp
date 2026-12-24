/* Not in the original: a box about a unit in a land battle that says more than the one of battle_draw_unit_info, which it replaces
 * while help_is_on. */
#include "game.h"

#include <stdarg.h>
#include <stdio.h>

enum { LINES = 5, ROOM = 40, BORDER = 7, LINE_GAP = 1, UNDER_TEXT = 3, TOP = 24, EDGE = 2, COMMANDER = 3, PANICKED = 3 };

typedef struct {
    char text[ROOM];
    uint16_t color;
} Line;

static uint16_t full_strength[256];             /* of each unit, when the battle begins */
static Line lines[LINES];
static int16_t count;
static bool stays;

void unit_box_begin(void)
{
    uint16_t unit;

    for (unit = 1; unit < battle_unit_count && unit < 256; unit++)
        full_strength[unit] = battle_units[unit].strength;
}

static void add(uint16_t color, const char *form, ...)
{
    va_list values;

    va_start(values, form);
    vsnprintf(lines[count].text, ROOM, form, values);
    va_end(values);
    lines[count++].color = color;
}

/* Every attack on a commander takes one of his few points. */
static void describe_commander(uint16_t unit)
{
    const BattleUnit *about = &battle_units[unit];

    if (about->side == 0) {
        add(COLOR_WHITE, "%s", text_at(commanders[battle_commander].name));
        add(COLOR_WHITE, "Charisma: %d", commanders[battle_commander].leadership);
        add(COLOR_WHITE, "Voice: %d", commanders[battle_commander].voice_range);
    } else
        add(COLOR_WHITE, "%s", unit_kind_names[COMMANDER]);
    add(COLOR_WHITE, "Wounds: %d/%d", full_strength[unit] - about->strength, full_strength[unit]);
}

static void describe_unit(uint16_t unit)
{
    const BattleUnit *about = &battle_units[unit];
    const char *name = unit_kind_names[about->kind];

    add(COLOR_WHITE, "%s%s", roman_numeral(unit), about->side == 0 ? cohort_name : " Unit");
    add(COLOR_WHITE, "%d/%d%s", about->strength, full_strength[unit], name);
    if (about->condition == PANICKED) {
        add(COLOR_RED, "Panicked");
        return;
    }
    add(courage_colors[about->morale / 25], "%s: %d", courage_names[about->morale / 25], about->morale);
    if (about->side != 0)
        return;
    if (commanders[battle_commander].status != 0)
        add(COLOR_RED, "Commander fallen");
    else {
        add(COLOR_WHITE, "Commander: +%d", battle_unit_morale(unit) - about->morale);
        if (battle_unit_hears_commander(unit))
            add(COLOR_WHITE, "Hears orders");
        else
            add(COLOR_RED, "Can't hear orders");
    }
}

/* In the original, the box about a unit that takes no orders is gone as soon as the player lets go of the button. This one stays until
 * the next click. */
void unit_box_keep(void)
{
    stays = mouse_present && help_is_on();
}

bool unit_box_stays(void)
{
    return stays;
}

void unit_box_close(void)
{
    if (!stays)
        return;
    stays = false;
    cursor_push(0);
    screen_show_area(0, 0, 319, 199);
    battle_draw_buttons();
    cursor_pop();
}

/* On the other side of the screen */
void unit_box_draw(uint16_t unit)
{
    const int16_t line_height = font.height + font.line_spacing + LINE_GAP;
    int16_t width = 0, left, i;
    Point place;

    if (battle_units[unit].strength == 0)
        return;
    count = 0;
    if (battle_units[unit].kind == COMMANDER)
        describe_commander(unit);
    else
        describe_unit(unit);
    for (i = 0; i < count; i++) {
        int16_t wide = text_width(lines[i].text);

        width = wide > width ? wide : width;
    }
    width += 2 * BORDER;
    battle_cell_to_screen(&battle_units[unit].cell, &place);
    left = place.x < 159 ? 319 - EDGE - width : EDGE;
    draw_box(left, TOP, left + width, TOP + count * line_height - UNDER_TEXT + 2 * BORDER - 1, menu_color);
    for (i = 0; i < count; i++) {
        text_color = lines[i].color;
        text_draw(lines[i].text, left + BORDER, TOP + BORDER + i * line_height);
    }
}
