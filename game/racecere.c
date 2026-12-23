#include "game.h"

/* 4:bdd4 - Load the pictures of the ceremonies. If something is missing, the game goes on without
 * the ceremonies. */
void ceremony_load(void)
{
    Archive archive;

    if ((ceremony_loaded = archive_open(0, &archive)) != 0) {
        if ((ceremony_loaded = background_load(3, &archive)) != 0)
            if ((ceremony_loaded = picture_load("gallery1.cbm", &archive, &ceremony_picture)) != 0) {
                ceremony_sprites = sprites_load("race2", &archive, 0);
                if (ceremony_sprites == 0) {
                    picture_free(&ceremony_picture);
                    ceremony_loaded = 0;
                }
            }
        archive_close(&archive);
    }
}

/* 4:be40 - Before the race: the player's chariot comes, stops, and waits for a click or a key. It
 * looks like a light one here, whatever the player drives. */
void ceremony_play_arrival(void)
{
    int16_t step, x, done;

    done = step = 0;
    x = 331;
    if (ceremony_loaded) {
        sound_play(SOUND_CEREMONY);
        keys_clear();
        draw_color = COLOR_BLACK;
        draw_filled(0, 0, 319, 199);
        sprite_draw(&ceremony_picture, 0, 0);
        surface_draw(&draw_target, &ceremony_ground, &backgrounds[3]);
        screen_save_area(0, 0, 319, 199);
        screen_flip();
        click_end();
        while (!done) {
            timer0_start();
            mouse_poll();
            surface_draw(&draw_target, &ceremony_ground, &backgrounds[3]);
            ceremony_draw_flame();
            ceremony_draw_chariot(0, x -= 6, step);
            if (x <= 56)
                break;
            step++;
            if (step >= 4)
                step = 0;
            while (timer0_elapsed() < 7)
                ;
            screen_flip();
            if (key_poll() || mouse_button)
                done = -1;
        }
        x = 62;
        step = 0;
        while (!done) {
            timer0_start();
            mouse_poll();
            surface_draw(&draw_target, &ceremony_ground, &backgrounds[3]);
            ceremony_draw_flame();
            ceremony_draw_chariot(0, x - 8, step + 4);
            while (timer0_elapsed() < 7)
                ;
            screen_flip();
            if (random_below(25) == 0) {
                step = (step + 1) & 1;  /* original: sub al, 0xff */
                if (x <= 62)
                    x++;
                else
                    x--;
            }
            if (key_poll() || mouse_button)
                done = -1;
        }
        screen_flip_end();
    }
    sound_stop();
    sound_free(SOUND_CEREMONY);
    keys_clear();
    if (mouse_button)
        click_end();
}

/* 4:bf9a - All chariots drive by, and the winner stops and waves. This is shown when the player has
 * won a race, and as the triumph at the end of the game. A click or a key ends it. The music of the
 * triumph goes on. Without the pictures nothing is drawn here, but in the end the hidden screen is
 * shown all the same. */
void ceremony_play_victory(uint8_t triumph)
{
    int8_t wave, shown, last;
    int16_t n, count, done;
    char pictures[10];
    int16_t x[10], driving[10], step[10];

    done = 0;
    last = 3;
    count = 4;
    if (ceremony_loaded) {
        draw_color = COLOR_BLACK;
        draw_filled(0, 0, 319, 199);
        if (triumph == 1) {
            count = 10;
            last = 9;
            sound_play(SOUND_TITLE);
            for (n = 0; n < 10; n++)
                pictures[n] = random_below(3);
        } else {
            sound_play(SOUND_CEREMONY);
            for (n = 0; (uint16_t)n < 4; n++)
                pictures[n] = chariots[n].type;
        }
        for (n = 0; n < count; n++) {
            x[n] = n * 90 + 331;
            driving[n] = -1;
            step[n] = 0;
        }
        x[last] += 45;
        pictures[last] = 0;
        keys_clear();
        sprite_draw(&ceremony_picture, 0, 0);
        surface_draw(&draw_target, &ceremony_ground, &backgrounds[3]);
        screen_save_area(0, 0, 319, 199);
        screen_flip();
        click_end();
        while (!done) {
            timer0_start();
            mouse_poll();
            surface_draw(&draw_target, &ceremony_ground, &backgrounds[3]);
            ceremony_draw_flame();
            for (n = 0; n < count; n++)
                if (driving[n]) {
                    ceremony_draw_chariot(pictures[n], x[n] -= 6, step[n]);
                    if (triumph == 1 && last == n)
                        sprite_draw(ceremony_sprites + 20, x[n] + 50, 142);
                    if (x[n] <= -90)
                        driving[n] = 0;
                    step[n]++;
                    if (step[n] >= 4)
                        step[n] = 0;
                }
            while (timer0_elapsed() < 7)
                ;
            screen_flip();
            if (key_poll() || mouse_button)
                done = -1;
            if (x[last] <= 56)
                break;
        }
        wave = shown = 0;
        step[last] = 0;
        while (!done) {
            timer0_start();
            mouse_poll();
            surface_draw(&draw_target, &ceremony_ground, &backgrounds[3]);
            ceremony_draw_flame();
            if (wave < 4) {
                ceremony_draw_chariot(wave + 11, x[last], step[last] + 4);
                if (triumph == 1)
                    sprite_draw(ceremony_sprites + wave + 21, x[last] + 50, 142);
            } else {
                ceremony_draw_chariot(0, x[last], step[last] + 4);
                if (triumph == 1)
                    sprite_draw(ceremony_sprites + 20, x[last] + 50, 142);
            }
            while (timer0_elapsed() < 7)
                ;
            screen_flip();
            if (++shown, wave < 5 && ceremony_wave_times[wave] < shown)
                wave++;
            if (wave <= 4 && random_below(15) == 0) {
                step[last] = (step[last] + 1) & 1;  /* original: sub al, 0xff */
                if (x[last] <= 56)
                    x[last]++;
                else
                    x[last]--;
            }
            if (key_poll() || mouse_button || shown > 75)
                done = -1;
        }
    }
    if (triumph != 1) {
        sound_stop();
        sound_free(SOUND_CEREMONY);
    }
    keys_clear();
    if (mouse_button)
        click_end();
    screen_flip_end();
}

/* 4:c2f2 */
void ceremony_free(void)
{
    if (ceremony_loaded) {
        picture_free(&ceremony_picture);
        sprites_free(ceremony_sprites);
        ceremony_loaded = 0;
    }
}
