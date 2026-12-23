#include "game.h"

/* 4:b14c - Draw all marks. With `moving` they go down as fast as the player's chariot goes up;
 * those that leave the track come in again at the top with new looks. */
void track_marks_draw(int16_t moving)
{
    uint16_t down, number;

    if (moving) {
        track_scroll += chariots[3].speed;
        down = track_scroll >> 4;
        track_scroll &= 15;
    } else
        down = 0;
    for (number = 0; number < 10; number++) {
        track_mark_draw(track_marks[number].x, track_marks[number].y, track_marks[number].looks);
        track_marks[number].y += down;
        if (track_marks[number].y > 170) {
            track_marks[number].x = random_below(77) * 4 + 5;
            track_marks[number].y = 45;
            track_marks[number].looks = random_below(0xffff);
        }
    }
}

/* 4:c26d - A chariot seen from the side, at a slow pace. The pictures are the three types of
 * chariot and, from 11 on, the winner who waves. The horses run in steps 0 to 3 and stand in 4 and
 * 5. */
void ceremony_draw_chariot(int16_t picture, int16_t x, int16_t step)
{
    sprite_draw(ceremony_sprites + picture + 5, x + 50, 142);
    sprite_draw(ceremony_sprites + step + 8, x, 130);
    sprite_draw(ceremony_sprites + (uint8_t)(step & 1) + 14, x + 67, 158);
}

/* 4:c2c9 - The moving part of the background (a flame, likely). */
void ceremony_draw_flame(void)
{
    sprite_draw(ceremony_sprites + ceremony_flame_step, 292, 35);
    if (++ceremony_flame_step >= 5)
        ceremony_flame_step = 0;
}

/* 4:cdfe - A box with a picture of the chariot, where the driver comes from, and, for computer
 * drivers, what they are like. */
void race_draw_driver(uint16_t chariot)
{
    int16_t middle, line;

    draw_box(driver_box_places[chariot].x, driver_box_places[chariot].y,
             driver_box_places[chariot].x + 100, driver_box_places[chariot].y + 80, menu_color);
    middle = driver_box_places[chariot].x + 50;
    line = font.line_spacing + font.height + 6;
    text_color = driver_box_colors[chariot];
    text_draw_centered(area_names[chariots[chariot].home], middle, driver_box_places[chariot].y + 6);
    if (chariot != 3)
        text_draw_centered(driver_temper_names[driver_temper[chariot]], middle, driver_box_places[chariot].y + line);
    text_draw_centered(chariot_type_names[chariots[chariot].type], middle, driver_box_places[chariot].y - line + 80);
    sprite_draw(chariot_sprites + driver_box_sprite[chariots[chariot].type], driver_box_places[chariot].x + 33,
                driver_box_places[chariot].y + 36);
}

/* 4:d3c2 - Whoever has reached the goal drives on, and can get through a fourth lap before the race
 * is over. There is no picture for that. The original draws what comes behind the last one in memory;
 * here, the last one stays. */
void race_draw_laps(void)
{
    enum { LAST_PICTURE = 3 };
    int8_t lap = 0;

    if (laps_driven > 0)
        lap = min(laps_driven, LAST_PICTURE);
    sprite_draw(lap_sprites + lap, 134, 185);
}

/* 4:d3f2 - Bring the status display up to date. `all_shown` is only 0 on the Tandy, where the same
 * has to be drawn on a second screen. */
void race_draw_status(uint16_t all_shown)
{
    race_draw_speed();
    if (player_stamina_changed)
        race_draw_stamina();
    if (player_wheels_changed)
        race_draw_wheels();
    if (laps_changed)
        race_draw_laps();
    if (all_shown)
        laps_changed = player_speed_changed = player_stamina_changed = player_wheels_changed = 0;
}

/* 4:d430 - The speed of the player's chariot, with a mark. */
void race_draw_speed(void)
{
    int16_t length;

    if (chariots[3].shown_action != 5) {
        length = (max(chariots[3].speed * 110 / 130, 0));
        draw_color = COLOR_GREEN;
        draw_filled(14, 183, length + 14, 186);
        draw_color = COLOR_LIGHT_GRAY;
        draw_filled(length + 14, 183, 124, 186);
        race_draw_speed_mark();
    }
}

/* 4:d483 - The mark shows how fast a curve can be taken: the farther outside, the faster. */
void race_draw_speed_mark(void)
{
    int16_t place;

    if (chariots[3].shown_action != 5) {
        draw_color = COLOR_RED;
        place = (uint8_t)(((chariot_positions[3].x / 16 > 15 ? 15 : chariot_positions[3].x / 16) + 15) * 4) * 110 / 130 + 13;
        draw_pixel_line(place, 183, place, 186);
    }
}

/* 4:d4ca */
void race_draw_stamina(void)
{
    int16_t length;

    if (chariots[3].shown_action != 5) {
        length = (max(chariots[3].stamina * 110 / 60, 0));
        draw_color = COLOR_RED;
        draw_filled(199, 179, length + 199, 181);
        draw_color = COLOR_LIGHT_GRAY;
        draw_filled(length + 199, 179, 309, 181);
    }
}

/* 4:d51c */
void race_draw_wheels(void)
{
    int16_t length;

    if (chariots[3].shown_action != 5) {
        length = (max(chariots[3].wheels * 110 / 20, 0));
        draw_color = COLOR_BLUE;
        draw_filled(199, 188, length + 199, 190);
        draw_color = COLOR_LIGHT_GRAY;
        draw_filled(length + 199, 188, 309, 190);
    }
}

/* 4:da5e */
void track_draw(void)
{
    draw_color = 7;
    if (graphics_display == 2)
        draw_color = 17;
    draw_filled(0, 61, 319, 170);
    track_marks_draw(0);
}
