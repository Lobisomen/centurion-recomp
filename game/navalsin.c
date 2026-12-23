#include "game.h"

/* 5:d636 - Show how the flagships that have lost sink. `sunk` has the ..._SHIP_SUNK flags. Before
 * that, ships_separate has left only the sea and the other ship on the hidden screen. Original
 * quirks: if pictures of a ship are missing, the archive stays open and nothing is freed. Two ships
 * of the same type share their pictures, and then the second shark is not put next to its ship. It
 * goes on from where it was in an earlier battle, unless looks_are_fixed. */
void flagships_sink(uint16_t sunk)
{
    int16_t roman_done, enemy_done, roman_loaded, enemy_loaded, number;
    Sprite *roman, *enemy;
    Archive archive;
    Rect roman_hull, enemy_hull;

    number = enemy_loaded = roman_loaded = enemy_done = roman_done = 0;
    enemy = roman = 0;
    if (sunk && archive_open(ARCHIVE_NAVAL_VGA, &archive)) {
        roman_hull = ship_hull_on_screen(1);
        enemy_hull = ship_hull_on_screen(0);
        if (sunk & 1) {
            *sinking_file = sinking_file_letters[ship_type[1]];
            roman = sprites_load(sinking_file, &archive, 0);
            if (roman == 0) {
                message_show("Failed to Load Human Sinking");
                return;
            }
            roman_loaded = -1;
            shark_x[0] = roman_hull.left;
            shark_y[0] = roman_hull.bottom + 4;
            if (shark_y[0] >= 185)
                shark_y[0] = roman_hull.top - 2;
            shark_frame[0] = 0;
        }
        if (sunk & 2) {
            if (roman && ship_type[1] == ship_type[0])
                enemy = roman;
            else {
                *sinking_file = sinking_file_letters[ship_type[0]];
                enemy = sprites_load(sinking_file, &archive, 0);
                if (enemy == 0) {
                    message_show("Failed to Load Computer Sinking");
                    return;
                }
                enemy_loaded = -1;
            }
            if (enemy_loaded || looks_are_fixed()) {
                shark_x[1] = enemy_hull.left;
                shark_y[1] = enemy_hull.bottom + 4;
                if (shark_y[1] >= 185)
                    shark_y[1] = enemy_hull.top - 2;
                shark_frame[1] = 1;
            }
        }
        shark_sprites = sprites_load("shark", &archive, 0);
        archive_close(&archive);
        draw_to_hidden_screen();
        if (roman)
            sprite_draw(roman, ship_positions[1].x, ship_positions[1].y);
        if (enemy)
            sprite_draw(enemy, ship_positions[0].x, ship_positions[0].y);
        draw_to_visible_screen();
        screen_show_area(0, 0, 319, 199);
        draw_to_hidden_screen();
        draw_color = 9;
        while (!roman_done || !enemy_done) {
            timer0_start();
            if (roman) {
                if (!rect_contains(shark_x[0], shark_y[0], &enemy_hull))
                    shark_draw(0);
                if (sinking_picture_count[ship_type[1]] > number) {
                    draw_filled(roman_hull.left, roman_hull.top, roman_hull.right, roman_hull.bottom);
                    sprite_draw(&roman[number], ship_positions[1].x, ship_positions[1].y);
                } else
                    roman_done = -1;
            } else
                roman_done = -1;
            if (enemy) {
                if (!rect_contains(shark_x[1], shark_y[1], &roman_hull))
                    shark_draw(1);
                if (sinking_picture_count[ship_type[0]] > number) {
                    draw_filled(enemy_hull.left, enemy_hull.top, enemy_hull.right, enemy_hull.bottom);
                    sprite_draw(&enemy[number], ship_positions[0].x, ship_positions[0].y);
                } else
                    enemy_done = -1;
            } else
                enemy_done = -1;
            screen_flip();
            number++;
            while (timer0_elapsed() < 14)
                ;
        }
        if (roman_loaded)
            sprites_free(roman);
        if (enemy_loaded)
            sprites_free(enemy);
        if (shark_sprites)
            sprites_free(shark_sprites);
    }
}
