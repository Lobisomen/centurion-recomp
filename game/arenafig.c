#include "game.h"

/* 3:b82e - The fight, until one of the two stays on the ground. `opponent` is the gladiator or
 * animal on the left, which the computer controls. */
void arena_fight(uint8_t opponent)
{
    uint16_t number;
    int16_t over, left_pause, right_pause, right_turns, left_turns, left_begins, right_begins, right_x, left_x;

    left_turns = right_turns = 6;
    blows_parried = blows_landed = crowd_cheers = crowd_boos = left_pause = right_pause = left_begins = right_begins = over = 0;
    crowd_noise = 1;
    right_fighter.strength = left_fighter.strength = 10;
    for (number = 0; number < right_fighter.quality; number++)
        right_fighter.strength += random_below(10);
    for (number = 0; number < left_fighter.quality; number++)
        left_fighter.strength += random_below(10);
    arena_draw_fighter_strength(1);
    arena_draw_fighter_strength(0);
    timer_start(1);
    crowd_mood = right_fighter.quality + left_fighter.quality + 2;
    draw_frame(79, 10, 234, 20, menu_color);
    arena_draw_crowd_mood(crowd_mood);
    keys_for_fight(FIGHT_ARENA);
    while (over == 0) {
        key_poll();
        keys_clear();
        if (right_fighter.step == 0xff || left_fighter.step == 0xff)
            over = -1;
        if (right_pause <= 0) {
            right_pause = (4 - right_fighter.quality) * 4;
            if (right_fighter.movements[right_fighter.step].flags & 1) {
                if (right_fighter.strength > 0)
                    switch (arrows_held) {
                    default:
                        right_fighter.step = 0;
                        break;
                    case 1:
                        if (right_fighter.x < 290)
                            right_fighter.step = 2;
                        break;
                    case 2:
                        if (right_fighter.x > 30)
                            right_fighter.step = 1;
                        break;
                    case 4:
                        right_fighter.step = 5;
                        break;
                    case 6:
                        right_fighter.step = 4;
                        break;
                    case 8:
                        if (right_fighter.step == 0) {
                            right_fighter.step = 7;
                            if (random_below(2))
                                right_fighter.step = 6;
                        }
                        break;
                    case 10:
                        right_fighter.step = 3;
                        break;
                    }
                else
                    right_fighter.step = 9;
                right_fighter.last_move = right_fighter.step;
                right_begins = -1;
            }
        }
        right_pause--;
        right_turns--;
        if (left_pause <= 0) {
            left_pause = (4 - left_fighter.quality) * 2;
            if (left_fighter.movements[left_fighter.step].flags & 1) {
                arena_choose_move(opponent);
                left_begins = -1;
            }
        }
        left_pause--;
        left_turns--;
        if (over == 0) {
            timer0_start();
            if (right_begins) {
                right_x = right_fighter.movements[right_fighter.step].advance + right_fighter.x;
                right_begins = 0;
            } else
                right_x = right_fighter.x;
            if (left_begins) {
                left_x = left_fighter.movements[left_fighter.step].advance + left_fighter.x;
                left_begins = 0;
            } else
                left_x = left_fighter.x;
            if (left_x < right_x) {
                right_fighter.x = right_x;
                left_fighter.x = left_x;
            } else if (random_below(2) == 0) {
                if (left_fighter.x < right_x)
                    right_fighter.x = right_x;
            } else if (right_fighter.x > left_x)
                left_fighter.x = left_x;
            arena_draw_fighters();
            if (right_turns == 0) {
                fighter_strike(&right_fighter, &left_fighter);
                arena_draw_fighter_strength(0);
                right_fighter.step = right_fighter.movements[right_fighter.step].next;
                right_begins = -1;
                right_turns = 6;
            }
            if (left_turns == 0) {
                fighter_strike(&left_fighter, &right_fighter);
                arena_draw_fighter_strength(1);
                left_fighter.step = left_fighter.movements[left_fighter.step].next;
                left_begins = -1;
                left_turns = 6;
            }
            while (timer0_elapsed() < 4)
                ;
            if (timer_elapsed(1) > 216) {
                crowd_mood_change(-1);
                timer_start(1);
            }
            if ((right_fighter.step == 0xff || left_fighter.step == 0xff)
                && (right_fighter.step == 0 || right_fighter.step == 0xff)
                && (left_fighter.step == 0 || left_fighter.step == 0xff))
                over = -1;
        }
    }
    keys_for_fight(FIGHT_NONE);
    keys_clear();
    sound_stop();
}

/* 3:bb6b - The crowd likes something (`change` is above 0) or not. After four reactions of the same
 * kind in a row it gets louder or quieter, and only then its sound starts again. */
void crowd_mood_change(int16_t change)
{
    crowd_mood += change;
    if (crowd_mood < 0)
        crowd_mood = 0;
    else if (crowd_mood > 30)
        crowd_mood = 30;
    arena_draw_crowd_mood(crowd_mood);
    if (change > 0) {
        crowd_boos = 0;
        crowd_cheers++;
        if (crowd_cheers > 3) {
            crowd_cheers = 0;
            crowd_noise++;
            if (crowd_noise > 2)
                crowd_noise = 2;
            sound_play(crowd_sounds[crowd_noise]);
        }
    } else {
        crowd_cheers = 0;
        crowd_boos++;
        if (crowd_boos > 3) {
            crowd_boos = 0;
            crowd_noise--;
            if (crowd_noise < 0)
                crowd_noise = 0;
            sound_play(crowd_sounds[crowd_noise]);
        }
    }
}

/* 3:bbf8 - If the step of the attacker has a blow, look whether it reaches the other one. The guard
 * against this kind of blow stops it. The crowd likes both. */
void fighter_strike(Fighter *attacker, Fighter *defender)
{
    int8_t blow;

    blow = attacker->movements[attacker->step].flags & 6;
    if (blow && absolute(defender->x - attacker->x) < 20) {
        if ((((int8_t)defender->movements[defender->step].flags & 24) >> 2) != blow) {
            blows_landed++;
            defender->strength -= attacker->quality + 1;
        } else
            blows_parried++;
        crowd_mood_change(1);
        timer_start(1);
    }
}

/* 3:be1a - What comes after the fight: the bout is counted, the player decides whether the loser
 * may live, and the dead are replaced. Nobody asks when one of the two was an animal: then the
 * loser is always dead. If both have collapsed, both are dead. The people want mercy if the fight
 * has made their mood more than twice as good. */
void arena_finish(uint8_t player, uint8_t opponent)
{
    int16_t surprise, passed, down, right_won, player_dies, opponent_dies, up, mercy_wanted, left_won;

    mercy_wanted = passed = surprise = down = up = opponent_dies = player_dies = left_won = right_won = 0;
    if ((right_fighter.quality + left_fighter.quality + 2) * 2 < crowd_mood)
        mercy_wanted = -1;
    if (right_fighter.strength > 0) {
        gladiators[player].bouts_won++;
        right_won = -1;
        if (right_fighter.quality < left_fighter.quality) {
            prestige_change(left_fighter.quality - right_fighter.quality);
            surprise = -1;
        }
        prestige_change(3);
    } else
        gladiators[player].bouts_lost++;
    if (left_fighter.strength > 0) {
        gladiators[opponent].bouts_won++;
        left_won = -1;
        if (right_fighter.quality > left_fighter.quality) {
            prestige_change(right_fighter.quality - left_fighter.quality);
            surprise = -1;
        }
        if (gladiators[opponent].style == 4)
            player_dies = -1;
    } else {
        gladiators[opponent].bouts_lost++;
        if (gladiators[opponent].style == 4)
            opponent_dies = -1;
    }
    if (surprise)
        prestige_change(3);
    if (right_won == 0 && left_won == 0) {
        prestige_change(3);
        player_dies = opponent_dies = -1;
    } else if (opponent_dies == 0 && player_dies == 0) {
        while (passed == 0) {
            timer0_start();
            if (right_won) {
                left_fighter.step = left_fighter.defeated_step;
                if (right_fighter.movements[right_fighter.step].flags & 1)
                    right_fighter.step = 1;
                right_fighter.x += right_fighter.movements[right_fighter.step].advance;
            } else {
                right_fighter.step = right_fighter.defeated_step;
                if (left_fighter.movements[left_fighter.step].flags & 1)
                    left_fighter.step = 1;
                left_fighter.x += left_fighter.movements[left_fighter.step].advance;
            }
            arena_draw_fighters();
            while (timer0_elapsed() < 4)
                ;
            if (left_fighter.x > right_fighter.x)
                passed = -1;
            right_fighter.step = right_fighter.movements[right_fighter.step].next;
            left_fighter.step = left_fighter.movements[left_fighter.step].next;
        }
        sprite_draw(arena_sprites + 3, 79, 20);
        arena_draw_crowd_mood(crowd_mood);
        if (mouse_present)
            cursor_show();
        message_show("Thumbs Up or Down?");
        while (up == 0 && down == 0) {
            let_time_pass();            /* or the arrow keys would never arrive */
            if (mouse_present) {
                mouse_poll();
                cursor_move(mouse_position.x, mouse_position.y);
                if (mouse_button) {
                    if (rect_contains(mouse_position.x, mouse_position.y, &thumb_up_area))
                        up = -1;
                    if (rect_contains(mouse_position.x, mouse_position.y, &thumb_down_area))
                        down = -1;
                }
            }
            if (arrows_held == 8)
                up = -1;
            else if (arrows_held == 4)
                down = -1;
        }
        keys_clear();
        if (down) {
            if (right_won) {
                opponent_dies = -1;
                right_fighter.step = 8;
                left_fighter.step = left_fighter.defeated_step;
            } else if (left_won) {
                player_dies = -1;
                left_fighter.step = 8;
                right_fighter.step = right_fighter.defeated_step;
            }
            arena_draw_fighters();
            if (mercy_wanted) {
                crowd_mood_change(-5);
                prestige_change(-5);
            } else {
                crowd_mood_change(5);
                prestige_change(5);
            }
        } else if (mercy_wanted) {
            crowd_mood_change(5);
            prestige_change(5);
        } else {
            crowd_mood_change(-5);
            prestige_change(-5);
        }
    }
    if (opponent_dies)
        gladiator_replace(opponent);
    if (player_dies)
        gladiator_replace(player);
}
