#include "game.h"

/* 4:c760 - The player can spend money for a better chance in the race. The bet is set aside
 * meanwhile. */
void race_cheat(void)
{
    uint16_t talents, spent, item;
    int16_t done;

    talents = treasury;
    done = spent = 0;
    treasury = talents_after_bet;
    menu_draw(&cheat_menu, 1);
    while (done == 0) {
        player_status_draw();
        province_status_draw(0);
        item = menu_choose(&cheat_menu, 0);
        switch (item) {
        case 0:
            if (treasury >= 10) {
                if (drivers_bribed >= 3)
                    message_show("All Opponents Bribed");
                else {
                    treasury -= 10;
                    spent += 10;
                    strcpy(file_buffer, driver_color_names[drivers_bribed]);
                    strcat(file_buffer, driver_bribed_text);
                    chariots[drivers_bribed].max_speed -= random_below(10);
                    drivers_bribed++;
                    message_show(file_buffer);
                }
            } else
                message_show(race_too_dear_text);
            break;
        case 1:
            if (treasury >= 30) {
                if (physician_hired)
                    message_show(only_once_text);
                else {
                    physician_hired = -1;
                    treasury -= 30;
                    spent += 30;
                    message_show(physician_text);
                    chariots[3].max_speed += random_below(10);
                }
            } else
                message_show(race_too_dear_text);
            break;
        case 2:
            if (treasury >= 50) {
                if (gods_invoked)
                    message_show(only_once_text);
                else {
                    gods_invoked = -1;
                    treasury -= 50;
                    spent += 50;
                    message_show(gods_text);
                    chariots[3].stamina += random_below(10) + 10;
                }
            } else
                message_show(race_too_dear_text);
            break;
        case 3:
        case 0xff:
            done = -1;
            break;
        }
        menu_draw_item(&cheat_menu, item, 0);
    }
    talents_after_bet = treasury;
    treasury = talents - spent;
}

/* 4:c8be - The player bets up to 100 talents on winning the race, if the treasury has that many.
 * The menu has the key + for betting more. But without a mouse this key chooses the selected item
 * in every menu, so it can also do something else here. */
void race_bet_choose(void)
{
    char text[80];
    uint16_t item, limit;
    int16_t done;

    done = item = 0;
    menu_draw(&bet_menu, 1);
    while (done == 0) {
        talents_after_bet = treasury - race_bet;
        player_talents_draw(talents_after_bet);
        strcpy(text, "Your Bet: ");
        strcat(text, int_to_text(race_bet, file_buffer));
        strcat(text, " Talents\nOdds: ");
        strcat(text, int_to_text(race_odds[chariots[3].type], file_buffer));
        strcat(text, " to 1");
        draw_filled(10, 150, 145, 180);
        text_draw_centered(text, 78, 150);
        limit = treasury;
        if (limit > 100)
            limit = 100;
        item = menu_choose(&bet_menu, item);
        switch (item) {
        case 0:
            race_bet = add_capped(race_bet, 10, limit);
            break;
        case 1:
            race_bet = subtract_floored(race_bet, 10, 0);
            break;
        case 2:
            race_bet = limit;
            break;
        case 3:
        case 0xff:
            done = -1;
            break;
        }
        menu_draw_item(&bet_menu, item, 0);
    }
}

/* 4:cefc - Once for each picture of the race: choose the next action of the player's chariot, with
 * the mouse, the arrow keys or both. Without a mouse, the chariot goes on in the last direction as
 * long as other keys are pressed. */
void player_chariot_steer(void)
{
    uint8_t key;
    int16_t strike, x, y, width, height;

    strike = 0;
    key = key_poll();
    keys_clear();
    if (chariots[3].racing && chariots[3].shown_action != 11 && chariots[3].action != 11) {
        if (mouse_present) {
            player_steering = 0;
            mouse_poll();
            x = steering_mouse.x - mouse_position.x;
            y = steering_mouse.y - mouse_position.y;
            if (mouse_position.x < 20 || mouse_position.x > 300 || mouse_position.y < 20 || mouse_position.y > 180) {
                mouse_move_to(160, 100);
                steering_mouse.x = 160;
                steering_mouse.y = 100;
            }
            width = absolute(x);
            height = absolute(y);
            if (height < width) {
                if (width > 2) {
                    if (x < 0)
                        player_steering |= 1;
                    else if (x > 0)
                        player_steering |= 2;
                }
            } else if (height > 2) {
                if (y < 0)
                    player_steering |= 8;
                else if (y > 0)
                    player_steering |= 4;
            }
            if (mouse_button) {
                if ((mouse_button & 2) && (mouse_button & 1))
                    strike = 1;
                else if (mouse_button & 2)
                    strike = 3;
                else if (mouse_button & 1)
                    strike = 2;
            }
            steering_mouse.x = mouse_position.x;
            steering_mouse.y = mouse_position.y;
        }
        if (mouse_present == 0 && key == 0)
            player_steering = 0;
        if (arrows_held) {
            if (arrows_held & 8) {
                player_steering |= 4;
                if (chariots[3].shown_action == 0) {
                    if (arrows_held & 1)
                        strike = 3;
                    else
                        strike = arrows_held & 2 ? 2 : 1;
                }
            } else {
                if (arrows_held & 4)
                    player_steering |= 8;
                if (arrows_held & 2)
                    player_steering |= 2;
                else if (arrows_held & 1)
                    player_steering |= 1;
            }
        }
        keys_clear();
        if (player_steering & 2)
            chariots[3].action = 9;
        else if (player_steering & 1)
            chariots[3].action = 10;
        else if (player_steering & 8)
            chariots[3].action = 8;
        if (strike)
            chariots[3].action = strike;
    }
}
