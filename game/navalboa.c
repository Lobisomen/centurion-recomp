#include "game.h"

/* 5:bc12 - The men of the two ships fight until one side has none left. Then a message tells the
 * result. The men on a ship that was attacked get more courage. The fight is shown for at least 20
 * pictures, even if it is decided earlier. For `attackers` see has_attacked. The fleets do not
 * matter here. */
void ships_fight(uint8_t roman_fleet, uint8_t enemy_fleet, uint16_t attackers)
{
    uint8_t pictures = 20;
    uint16_t romans, enemies, picture;
    int16_t x, y, roman_y;

    (void)roman_fleet;
    (void)enemy_fleet;
    keys_clear();
    speed_name_time = 0;
    timer0_wait(36);
    if (attackers & 2)
        ship_courage[0] += 10;
    if (attackers & 1)
        ship_courage[1] += 10;
    ship_oar_frame[0] = ship_oar_frame[1] = 6;
    losses_delay = 72;
    x = (ship_positions[1].x + ship_positions[0].x) / 2;
    roman_y = ship_positions[0].y;
    y = (ship_positions[1].y + roman_y) / 2;
    while ((ship_men[0] && ship_men[1]) || pictures)
        if (timer_elapsed(2) > 8) {
            timer_start(2);
            if (pictures)
                pictures--;
            if (timer_elapsed(8) > losses_delay) {
                timer_start(8);
                losses_delay = random_below(108);
                romans = boarding_losses(0, ship_courage[0]);
                enemies = boarding_losses(1, ship_courage[1]);
                ship_men[1] = subtract_floored(ship_men[1], romans, 0);
                ship_men[0] = subtract_floored(ship_men[0], enemies, 0);
            }
            draw_color = 9;
            sea_draw(0, 0, 319, 185);
            ships_glide_record();
            ship_draw(1);
            ship_draw(0);
            picture = random_below(3);
            sea_battle_draw(smoke_sprites + picture, x, y);
            naval_draw_status();
            screen_flip();
            ships_glide_show();
        }
    ships_glide_end();
    if (ship_men[0] == 0) {
        ship_condition[0] = 0;
        boarding_words[7] = boarding_words[3];
    }
    if (ship_men[1] == 0) {
        ship_condition[1] = 0;
        boarding_words[7] = ship_condition[0] == 0 ? boarding_words[4] : boarding_words[2];
    }
    screen_save_scene();
    screen_flip_end();
    font = normal_font;
    boarding_words[5] = attackers & 2 ? boarding_words[0] : boarding_words[1];
    strcpy(file_buffer, boarding_words[5]);
    strcat(file_buffer, boarding_words[6]);
    strcat(file_buffer, boarding_words[7]);
    message_show(file_buffer);
    font = small_font;
}

/* 5:d41c - Part the two ships before one of them sinks. It turns its bow to the right, by the
 * shorter way, likely because the pictures of a sinking ship show it only like that. Meanwhile the
 * other one rows backwards until it is clear of the wreck. In the end, the hidden screen has only
 * the sea and the ship that is left, ready for these pictures. If both ships sink, it has only the
 * sea, and nothing moves. `sunk` has the ..._SHIP_SUNK flags. */
void ships_separate(uint16_t sunk)
{
    int8_t turn;
    int16_t ready = 0, touching;
    uint16_t loser, winner, picture;
    int16_t smoke_x, smoke_y;
    Rect hull, outline;

    if (sunk) {
        draw_color = 9;
        if (sunk == 3) {
            draw_to_hidden_screen();
            sea_draw(0, 0, 319, 185);
        } else {
            if (sunk & 1) {
                loser = 1;
                hull = ship_hull_on_screen(1);
                winner = 0;
            } else {
                loser = 0;
                hull = ship_hull_on_screen(0);
                winner = 1;
            }
            ship_oar_frame[winner] = 6;
            ship_oar_frame[loser] = 3;
            outline = ship_outline(winner);
            turn = 1;
            if (ship_heading[loser] > 4 && ship_heading[loser] < 12)
                turn = -1;
            smoke_x = ship_positions[loser].x;
            smoke_y = ship_positions[loser].y;
            if (rect_intersect(&outline, &hull, 0)) {
                smoke_x += ship_positions[winner].x;
                smoke_x /= 2;
                smoke_y += ship_positions[winner].y;
                smoke_y /= 2;
            }
            while (ready == 0) {
                timer0_start();
                sea_draw(0, 0, 319, 185);
                ships_glide_record();
                touching = rect_intersect(&outline, &hull, 0);
                if (touching) {
                    ship_positions[winner].x += back_off_x[ship_heading[winner]];
                    ship_positions[winner].y += back_off_y[ship_heading[winner]];
                    ship_glide(winner, 14);
                    if (--ship_oar_frame[winner] < 0)
                        ship_oar_frame[winner] = 6;
                    if (ship_oar_frame[winner] == 5)
                        ship_oar_frame[winner] = 3;
                    outline = ship_outline(winner);
                }
                if (ship_heading[loser] == 4) {
                    if (touching == 0)
                        ready = -1;
                } else {
                    ship_heading[loser] += turn;
                    ship_heading[loser] &= 15;
                }
                ship_draw(winner);
                ship_draw(loser);
                picture = random_below(3);
                sea_battle_draw(smoke_sprites + picture, smoke_x, smoke_y);
                screen_flip();
                ships_glide_show();
                while (timer0_elapsed() < 14)
                    ;
            }
            ship_oar_frame[loser] = 6;
            ships_glide_end();
            screen_save_scene();
            screen_flip_end();
            draw_to_hidden_screen();
            sea_draw(0, 0, 319, 185);
            ship_draw(winner);
        }
    }
}
