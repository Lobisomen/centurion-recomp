#include "game.h"

/* 2:b878 - The next action of a unit begins: select its pictures. A unit that has fallen is taken
 * off the map. */
void battle_unit_animate(uint16_t unit)
{
    uint8_t animation, facing;

    if (battle_units[unit].action == 4) {
        battle_units[unit].condition = 4;
        battle_unit_lift(unit);
    } else {
        if ((battle_units[unit].next_action & 15) == 2) {
            animation = unit_animations[battle_units[unit].next_action & 15][battle_units[unit].kind][(battle_units[unit].next_action & 48) >> 4];
            facing = battle_units[unit].facing;
            if (facing == 2 || facing == 1)
                animation++;
        } else
            animation = unit_animations[battle_units[unit].next_action & 15][battle_units[unit].kind][battle_units[unit].facing];
        battle_units[unit].animation = animation;
        battle_units[unit].action = battle_units[unit].next_action;
        battle_units[unit].next_action = battle_action_after[battle_units[unit].next_action & 15];
    }
}

/* 2:b97d - Add a unit to the list. With `advance` its animation moves on by one step. */
void battle_draw_add(uint16_t unit, uint16_t advance)
{
    uint8_t frame;
    uint16_t picture;

    if (battle_units[unit].condition != 4) {
        if (battle_frames[battle_units[unit].animation][0] == 255)
            frame = battle_units[unit].step;
        else
            frame = battle_frames[battle_units[unit].animation][battle_units[unit].step];
        picture = frame + battle_first_picture[battle_units[unit].animation];
        battle_draw_list[battle_draw_count].place = battle_units[unit].cell.column << 8 | battle_units[unit].cell.row;
        battle_draw_list[battle_draw_count].picture = picture;
        if (battle_units[unit].side == 1)
            battle_draw_list[battle_draw_count].picture += 191;
        battle_draw_list[battle_draw_count].step = battle_units[unit].step;
        battle_draw_list[battle_draw_count].animation = battle_units[unit].animation;
        battle_draw_count++;
        glide_note_unit(unit);
        if (advance) {
            battle_units[unit].step++;
            if (battle_units[unit].step >= battle_animation_steps[battle_units[unit].animation])
                battle_units[unit].step = 0;
        }
    }
}

/* 2:ba5c */
void battle_draw_clear(void)
{
    BattleDraw *draw;

    battle_draw_count = 0;
    for (draw = battle_draw_list; draw < &battle_draw_list[36]; draw++) {
        draw->place = 0;
        draw->animation = draw->step = 0;
    }
}

/* 2:ba7f - Find the order in which the units are drawn. */
void battle_draw_arrange(void)
{
    uint16_t *order;
    uint16_t number;

    for (number = 0, order = battle_draw_order; number < battle_draw_count; number++)
        *order++ = number;
    if (battle_draw_count)
        battle_draw_sort(battle_draw_order, 0, battle_draw_count - 1);
}

/* What an entry of battle_draw_list looks like, and where */
GlidePicture battle_draw_picture(uint16_t entry)
{
    GlidePicture found;
    Point screen;
    Sprite *sprites = 0;
    BattleCell cell;
    FrameOffset *offsets;
    uint16_t picture, file;
    uint8_t step;

    cell.row = battle_draw_list[entry].place;
    cell.column = battle_draw_list[entry].place >> 8;
    battle_cell_to_screen(&cell, &screen);
    step = battle_draw_list[entry].step;
    offsets = battle_frame_offsets[battle_draw_list[entry].animation];
    picture = battle_draw_list[entry].picture;
    for (file = 0; file < 7; file++)
        if ((uint16_t)battle_pictures[file].first_picture <= picture) {
            sprites = battle_pictures[file].sprites;
            picture -= battle_pictures[file].first_picture;
            break;
        }
    found = (GlidePicture){ sprites + picture, (float)(offsets[step].x + screen.x), (float)(offsets[step].y + screen.y - 4) };
    elephant_place(&found, &battle_draw_list[entry]);
    return found;
}

/* 2:baa2 */
void battle_draw_units(void)
{
    int16_t number;

    for (number = 0; (uint16_t)number < battle_draw_count; number++) {
        GlidePicture unit = battle_draw_picture(battle_draw_order[number]);

        sprite_draw(unit.sprite, (int16_t)unit.x, (int16_t)unit.y);
    }
}

/* 2:bb7d - Draw all units that are still there. */
void battle_draw(void)
{
    uint16_t unit;

    battle_draw_clear();
    for (unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].condition != 4)
            battle_draw_add(unit, 0);
    battle_draw_arrange();
    battle_draw_units();
}

/* 2:bbae */
void battle_draw_background(void)
{
    surface_draw(&draw_target, &battle_place, &backgrounds[BACKGROUND_BATTLEFIELD + battle_terrain]);
}

/* 2:bd97 - Sort numbers of list entries by place (quicksort). */
void battle_draw_sort(uint16_t *numbers, int16_t first, int16_t last)
{
    int16_t low, high, middle;
    uint16_t number;

    low = first;
    high = last;
    middle = battle_draw_list[numbers[(low + high) >> 1]].place;
    do {
        while (battle_draw_list[numbers[low]].place < middle && low < last)
            low++;
        while (battle_draw_list[numbers[high]].place > middle && first < high)
            high--;
        if (high >= low) {
            number = numbers[low];
            numbers[low] = numbers[high];
            numbers[high] = number;
            low++;
            high--;
        }
    } while (high >= low);
    if (first < high)
        battle_draw_sort(numbers, first, high);
    if (last > low)
        battle_draw_sort(numbers, low, last);
}

/* 2:d95d */
void battle_draw_buttons(void)
{
    uint16_t number;

    cursor_push(0);
    text_color = COLOR_WHITE;
    for (number = 0; number < 4; number++) {
        draw_box(battle_buttons[number].left, battle_buttons[number].top, battle_buttons[number].right, battle_buttons[number].bottom, menu_color);
        text_draw(battle_button_names[number], battle_buttons[number].left + 5, battle_buttons[number].top + 5);
    }
    cursor_pop();
}

/* 2:da65 - Draw the way on which the orders of a unit lead it, and for the commander how far his
 * voice reaches. */
void battle_draw_orders(uint16_t unit)
{
    Point points[4];
    BattleCell cell;
    uint8_t kind, facing, distance;
    uint16_t number;

    if (battle_units[unit].condition != 4) {
        draw_color = COLOR_BLUE;
        cursor_push(0);
        kind = battle_units[unit].kind;
        facing = battle_units[unit].facing;
        for (number = 0; number < 4; number++)
            points[number].x = points[number].y = -1;
        cell = battle_units[unit].cell;
        battle_unit_center(kind, facing, &cell, &points[0]);
        for (number = 0; number < 3; number++)
            if (battle_units[unit].orders[number] != 128) {
                facing = (int8_t)battle_units[unit].orders[number] >> 6 & 3;
                distance = battle_units[unit].orders[number] & 63;
                switch (facing) {
                case 0:
                    cell.row += distance;
                    break;
                case 1:
                    cell.column += distance;
                    break;
                case 2:
                    cell.row -= distance;
                    break;
                case 3:
                    cell.column -= distance;
                    break;
                }
                battle_unit_center(kind, facing, &cell, &points[number + 1]);
            } else
                draw_square(points[0].x, points[0].y);
        for (number = 1; number < 4; number++)
            if (points[number].x != -1 && points[number].y != -1 && points[number - 1].x != -1 && points[number - 1].y != -1)
                line_walk(points[number - 1].x, points[number - 1].y, points[number].x, points[number].y, draw_square);
        if (kind == 3)
            battle_draw_voice_range(unit);
        cursor_pop();
    }
}

/* 2:dbba - Mark the squares up to which the units hear the Roman commander. */
void battle_draw_voice_range(uint16_t unit)
{
    circle_walk(battle_units[unit].cell.row, battle_units[unit].cell.column,
                commanders[battle_commander].voice_range, battle_mark_square);
}

/* 2:dbef */
void battle_mark_square(int16_t row, int16_t column)
{
    BattleCell cell;
    Point place;

    cell.row = row;
    cell.column = column;
    battle_cell_to_screen(&cell, &place);
    draw_square(place.x, place.y);
}

/* 2:dca2 - A box about a unit, on the other side of the screen. */
void battle_draw_unit_info(uint16_t unit)
{
    char number[34];
    Rect window;
    Point screen, end, corner;
    int16_t width, height, line_height;

    if (help_is_on()) {
        unit_box_draw(unit);
        return;
    }
    line_height = font.height + font.line_spacing;
    if (battle_units[unit].strength) {
        battle_cell_to_screen(&battle_units[unit].cell, &screen);
        corner.x = 2;
        corner.y = 24;
        if (screen.x < 159) {
            corner.x = 247;
            corner.y = 24;
        }
        end.x = corner.x + 70;
        end.y = corner.y + 40;
        if (battle_units[unit].kind != 3) {
            draw_box(corner.x, corner.y, end.x, end.y, menu_color);
            strcpy(file_buffer, roman_numeral(unit));
            if (battle_units[unit].side != 1)
                strcat(file_buffer, cohort_name);
            else
                strcat(file_buffer, " Unit");
            text_color = COLOR_WHITE;
            text_draw(file_buffer, corner.x + 5, corner.y + 5);
            int_to_text(battle_units[unit].strength, file_buffer);
            strcat(file_buffer, unit_kind_names[battle_units[unit].kind]);
            text_draw(file_buffer, corner.x + 5, corner.y + line_height + 5);
            if (battle_units[unit].condition == 3) {
                text_color = COLOR_RED;
                text_draw("Panicked", corner.x + 5, corner.y + line_height * 2 + 5);
            } else {
                text_color = courage_colors[battle_units[unit].morale / 25];
                text_draw(courage_names[battle_units[unit].morale / 25], corner.x + 5, corner.y + line_height * 2 + 5);
            }
        } else {
            if (battle_units[unit].side == 1)
                strcpy(file_buffer, unit_kind_names[3]);
            else {
                strcpy(file_buffer, text_at(commanders[battle_commander].name));
                strcat(file_buffer, "\nCharisma:");
                strcat(file_buffer, int_to_text(commanders[battle_commander].leadership, number));
                strcat(file_buffer, "\nVoice:");
                strcat(file_buffer, int_to_text(commanders[battle_commander].voice_range, number));
            }
            window = text_box(file_buffer, 0, 0, 0, 0);
            width = (window.right += 7) - (window.left -= 7);
            height = (window.bottom += 7) - (window.top -= 7);
            if (screen.x < 159) {
                window.right = 317;
                window.left = 317 - width;
            } else {
                window.left = 2;
                window.right = width + 2;
            }
            draw_box(window.left, window.top = 24, window.right, window.bottom = height + 24, menu_color);
            text_color = COLOR_WHITE;
            text_draw_centered(file_buffer, (window.right + window.left) / 2, window.top + 7);
        }
    }
}
