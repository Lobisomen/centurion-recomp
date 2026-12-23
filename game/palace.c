#include "game.h"

/* 0:4872 - A visitor walks into the hall and to the queen. After that only the guard moves. */
void palace_play(void)
{
    int16_t step;

    if (palace_sprites) {
        draw_to_hidden_screen();
        sprite_draw(palace_sprites, 0, 0);
        sprite_draw(palace_sprites + 1, 224, 0);
        sprite_draw(palace_sprites + 2, palace_guard_x[0], 0);
        draw_to_visible_screen();
        screen_show_area(0, 0, 319, 63);
        pause_wait(72);
        for (step = 0; step < 13; step++) {
            timer0_start();
            sprite_draw(palace_sprites + step + 3, 85, 3);
            palace_move_guard(step);
        }
        for (step = 13; step < 28; step++) {
            timer0_start();
            palace_move_guard(step);
        }
    }
}

/* 0:490f - The guard in the foreground moves a little. Then wait until it is time for the next
 * step; the caller has started the timer. */
void palace_move_guard(uint16_t step)
{
    if (palace_guard_x[step]) {
        draw_to_hidden_screen();
        sprite_draw(palace_sprites + 1, 224, 0);
        sprite_draw(palace_sprites + 2, palace_guard_x[step], 0);
        draw_to_visible_screen();
        screen_show_area(224, 0, 319, 63);
    }
    while (timer0_elapsed() < 14)
        ;
}

/* 0:656f - A short flash of lightning above the queen's ship. The hidden screen has the picture
 * without it. */
void palace_lightning(void)
{
    sprite_draw(queen_sprites + 3, 0, 0);
    pause_wait(9);
    screen_show_area(0, 0, 319, 63);
}
