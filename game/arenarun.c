#include "game.h"

/* 3:b110 - Hold a show with gladiators: the player chooses the two fighters, and controls the one
 * on the right. If the player gives up the choice, there can still be a show in the same turn. As
 * in the original, nobody checks whether all sprites could be loaded. */
void arena_run(void)
{
    int16_t ready;
    Archive archive;
    Sprite title;

    ready = archive_open(6, &archive);
    if (ready) {
        ready &= background_load(4, &archive);
        if (ready & picture_load("coloseum.cbm", &archive, &title)) {
            draw_to_hidden_screen();
            draw_color = COLOR_BLACK;
            draw_filled(0, 0, 319, 199);
            sprite_draw(&title, 0, 0);
            draw_to_visible_screen();
            picture_free(&title);
            screen_show_area(0, 0, 319, 199);
        }
        gladiator_sprites = sprites_load("show", &archive, 0);
        arena_sprites = sprites_load("arena", &archive, 0);
        cursor_push(0);
        text_color = COLOR_WHITE;
        sound_free(1);
        sound_load(4);
        sound_load(5);
        sound_load(6);
        sound_load(7);
        sound_play(4);
        timer0_start();
        while (timer0_elapsed() < 432 && key_poll() == 0 && mouse_button == 0)
            ;
        sound_play(7);
        if (arena_choose_fighters() == 0) {
            sound_free(4);
            sound_free(5);
            sound_free(6);
            sound_free(7);
            sprites_free(gladiator_sprites);
            sprites_free(arena_sprites);
            archive_close(&archive);
            cursor_pop();
            sound_stop();
            return;
        }
        sound_play(5);
        arena_draw_hall();
        text_draw_centered("VERSUS", 160, 125);
        arena_draw_gladiator(5, player_gladiator, -1);
        arena_draw_gladiator(3, opponent_gladiator, 0);
        sprites_free(gladiator_sprites);
        fighter_sprites[0] = sprites_load(text_at(fighter_files_right[gladiators[player_gladiator].weapon]), &archive, 0);
        fighter_sprites[1] = sprites_load(text_at(fighter_files_left[gladiators[opponent_gladiator].weapon]), &archive, 0);
        archive_close(&archive);
        sound_play(4);
        message_show("");
        draw_to_hidden_screen();
        draw_color = COLOR_BLACK;
        draw_filled(0, 0, 319, 199);
        sprite_draw(arena_sprites, 0, 0);
        surface_draw(&draw_target, &arena_corner, &backgrounds[4]);
        draw_to_visible_screen();
        screen_show_area(0, 0, 319, 199);
        arena_place_fighters(player_gladiator, opponent_gladiator);
        arena_draw_fighters();
        sound_play(5);
        campaign_counts.games_sponsored++;
        if (games_chance[0] > 10)
            games_chance[0] = 10;
        games_wanted[0] = 0;
        arena_fight(opponent_gladiator);
        draw_to_visible_screen();
        last_show_turn = turn_number;
        arena_finish(player_gladiator, opponent_gladiator);
        draw_to_visible_screen();
        sound_stop();
        sound_free(4);
        sound_free(5);
        sound_free(6);
        sound_free(7);
        message_show("");
        gladiators[opponent_gladiator].status = gladiators[player_gladiator].status = 0;
        sprites_free(arena_sprites);
        sprites_free(fighter_sprites[0]);
        sprites_free(fighter_sprites[1]);
        cursor_pop();
    } else
        message_show("Can't Load Gladiator Graphics");
}
