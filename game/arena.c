#include "game.h"

/* 3:b4d3 - Make the gladiators who were offered but not chosen available again. */
void arena_release_candidates(uint8_t *candidates)
{
    int16_t number, gladiator;

    for (number = 0; number < 6; number++) {
        gladiator = candidates[number];
        if (gladiators[gladiator].status == 3)
            gladiators[gladiator].status = 0;
    }
}

/* 3:bc7c - Choose the next movement of the computer's fighter. */
void arena_choose_move(uint8_t gladiator)
{
    int16_t close, near_enough;
    uint16_t number;

    near_enough = close = 0;
    if (left_fighter.strength <= 0)
        left_fighter.step = gladiators[gladiator].style == 4 ? 4 : 9;
    else {
        arena_reaction += left_fighter.quality + difficulty[2] + 5;
        if (arena_reaction >= 30) {
            arena_reaction = 0;
            if (left_fighter.x + 20 >= right_fighter.x)
                close = -1;
            if (left_fighter.x + 36 >= right_fighter.x && close == 0)
                near_enough = -1;
            switch (gladiators[gladiator].style) {
            case 0:
                if (close)
                    left_fighter.step = random_below(2) ? 3 : 4;
                else
                    left_fighter.step = 1;
                break;
            case 1:
                if (near_enough)
                    left_fighter.step = 1;
                else if (close)
                    left_fighter.step = careful_moves[random_below(10)];
                else
                    left_fighter.step = 2;
                break;
            case 2:
            case 3:
                if (close)
                    left_fighter.step = mixed_moves[random_below(10)];
                else if (near_enough)
                    left_fighter.step = 1;
                else {
                    number = random_below(4);
                    if (number >= 2) {
                        left_fighter.step = 6;
                        if (number == 3)
                            left_fighter.step = 7;
                    } else
                        left_fighter.step = 5;
                }
                break;
            case 4:
                if (left_fighter.strength > 5)
                    if (near_enough)
                        left_fighter.step = 1;
                    else
                        left_fighter.step = close ? 3 : 1;
                else if (left_fighter.x < 30)
                    left_fighter.step = 3;
                else
                    left_fighter.step = close ? 3 : 2;
                break;
            }
            if (gladiators[gladiator].style != 4) {
                if (left_fighter.step == 1 && left_fighter.x > 290)
                    left_fighter.step = 4;
                if (left_fighter.step == 2 && left_fighter.x < 30)
                    left_fighter.step = random_below(2) ? 6 : 5;
            } else if ((left_fighter.step == 1 && left_fighter.x > 290) || (left_fighter.step == 2 && left_fighter.x < 30))
                left_fighter.step = 3;
        }
    }
}

/* 3:c129 - A dead gladiator's place is taken by a new one of the same name. */
void gladiator_replace(uint16_t gladiator)
{
    gladiators[gladiator].bouts_lost = 0;
    gladiators[gladiator].bouts_won = 0;
    gladiators[gladiator].number++;
    if (gladiators[gladiator].style != STYLE_ANIMAL) {
        gladiators[gladiator].weapon = random_below(WEAPON_COUNT);
        gladiators[gladiator].style = random_below(STYLE_COUNT);
    }
    gladiators[gladiator].status = GLADIATOR_AVAILABLE;
}

/* 3:c2b8 - Put two gladiators into the arena, facing each other. */
void arena_place_fighters(uint8_t right, uint8_t left)
{
    right_fighter.quality = gladiators[right].quality;
    left_fighter.quality = gladiators[left].quality;
    right_fighter.step = left_fighter.step = 0;
    right_fighter.movements = (MovementStep *)text_at(movements_right[gladiators[right].weapon]);
    left_fighter.movements = (MovementStep *)text_at(movements_left[gladiators[left].weapon]);
    right_fighter.defeated_step = defeated_step_right[gladiators[right].weapon];
    left_fighter.defeated_step = defeated_step_left[gladiators[left].weapon];
    right_fighter.x = 192;
    left_fighter.x = 127;
    right_fighter.y = left_fighter.y = 175;
}
