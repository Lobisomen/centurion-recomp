#include "game.h"

/* 3:b6ac - Draw the empty hall in two rows of three places. */
void arena_draw_hall(void)
{
    uint16_t number;

    draw_to_hidden_screen();
    draw_color = COLOR_BLUE;
    draw_filled(0, 0, 319, 199);
    for (number = 0; number < 16; number++) {
        draw_color = hall_stripes[number].color;
        draw_horizontal(0, hall_stripes[number].y, 319);
    }
    for (number = 0; number < 14; number++)
        sprite_draw(arena_sprites + hall_parts[number].sprite, hall_parts[number].x, hall_parts[number].y);
    draw_to_visible_screen();
    screen_show_area(0, 0, 319, 199);
}

/* 3:b71c - Draw a gladiator with his name and the bouts he has won in one of the six places of the
 * hall. Animals always look to the right. */
void arena_draw_gladiator(uint16_t place, uint16_t gladiator, int16_t faces_right)
{
    int16_t x, y, left;
    uint16_t picture;
    char name[40];

    y = place / 3 * 100 + 87;
    x = place % 3 * 106 + 56;
    strcpy(name, text_at(gladiators[gladiator].name));
    if (gladiators[gladiator].style != 4 && gladiators[gladiator].number != 1)
        strcat(name, roman_numeral(gladiators[gladiator].number));
    text_draw_centered(name, x, y - 80);
    if (gladiators[gladiator].bouts_won) {
        text_draw_centered("Bouts Won", x, y - 70);
        text_draw_centered(roman_numeral(gladiators[gladiator].bouts_won), x, y - 60);
    }
    if (faces_right) {
        picture = gladiators[gladiator].weapon;
        left = x - 10;
    } else {
        picture = gladiators[gladiator].weapon + 2;
        left = x + 10;
        if (gladiators[gladiator].style == 4)
            left += 15;
    }
    sprite_draw(gladiator_sprites + picture, left, y);
}

/* 3:c179 - How much the crowd likes the fight, from 0 to 30. The bar can be 145 pixels long, but
 * the frame has only room for 139, so the end is cleared again. */
void arena_draw_crowd_mood(int16_t mood)
{
    int16_t length;

    length = mood * 145 / 30;
    if (length < 0)
        length = 0;
    else if (length > 145)
        length = 145;
    draw_color = COLOR_WHITE;
    draw_filled(82, 13, length + 82, 17);
    draw_color = menu_color;
    draw_filled(length + 82, 13, 221, 17);
}

/* 3:c1d4 - The one on the right is in front, unless the other one lies on the ground. */
void arena_draw_fighters(void)
{
    uint8_t right_picture, left_picture;

    draw_to_hidden_screen();
    surface_draw(&draw_target, &arena_corner, &backgrounds[4]);
    right_picture = right_fighter.movements[right_fighter.step].picture;
    left_picture = left_fighter.movements[left_fighter.step].picture;
    if (left_fighter.step != left_fighter.defeated_step) {
        sprite_draw(fighter_sprites[1] + left_picture, left_fighter.x, left_fighter.y);
        sprite_draw(fighter_sprites[0] + right_picture, right_fighter.x, right_fighter.y);
    } else {
        sprite_draw(fighter_sprites[0] + right_picture, right_fighter.x, right_fighter.y);
        sprite_draw(fighter_sprites[1] + left_picture, left_fighter.x, left_fighter.y);
    }
    draw_to_visible_screen();
    screen_show_area(0, 126, 319, 185);
}

/* 3:c28f */
void arena_draw_fighter_strength(int16_t on_the_right)
{
    int16_t strength;

    draw_color = COLOR_GRAY;
    strength = on_the_right == 0 ? left_fighter.strength : right_fighter.strength;
    arena_draw_strength(strength, on_the_right);
}

/* 3:c332 - A bar at the lower edge of the screen that gets shorter towards its corner. 50 is full. */
void arena_draw_strength(int16_t strength, uint16_t on_the_right)
{
    uint16_t lost;
    int16_t length;

    lost = 8;
    if (graphics_display == 2)
        lost = 54;
    strength = strength < 0 ? 0 : strength;
    length = strength * 128 / 50;
    draw_color = COLOR_RED;
    if (on_the_right == 0) {
        draw_filled(0, 188, length, 193);
        draw_color = lost;
        draw_filled(length, 188, 128, 193);
    } else {
        draw_filled(319, 188, 319 - length, 193);
        draw_color = lost;
        draw_filled(319 - length, 188, 191, 193);
    }
}
