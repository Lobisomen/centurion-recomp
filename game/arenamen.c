#include "game.h"

/* 3:b3bb - Let the player choose a gladiator and an opponent, and pay for both. Returns false if
 * the player does not have enough talents, or gives up. After giving up at the second choice, the
 * first gladiator is available again, but the talents for the training are lost. If there are
 * fewer than 6 gladiators, the original leaves the other places of the list the way they are in
 * memory. Here they belong to the first gladiator. With bugs_are_fixed, the talents come back, and
 * so do gladiators that have been lost in arena_choose_gladiator earlier. */
int16_t arena_choose_fighters(void)
{
    uint8_t candidates[6] = { 0 };
    uint16_t talents, place, start, gladiator;

    if (treasury < 20) {
        message_show("You Cannot Afford\nTwo Gladiators.");
        return 0;
    }
    talents = treasury;
    if (bugs_are_fixed())
        for (gladiator = 0; gladiator < 10; gladiator++)
            if (gladiators[gladiator].status == 1)
                gladiators[gladiator].status = 0;
    arena_draw_hall();
    for (place = 0; place < 6; place++) {
        gladiator = start = random_below(10);
        do {
            if (gladiators[gladiator].status == 0) {
                candidates[place] = gladiator;
                gladiators[gladiator].status = 3;
                break;
            }
            gladiator = (uint16_t)(gladiator + 1) % 10;
        } while (gladiator != start);
        arena_draw_gladiator(place, gladiator, -1);
    }
    message_show("Select a Gladiator\nfor You to Control");
    player_gladiator = arena_choose_gladiator(candidates);
    if (player_gladiator == 0xff) {
        arena_release_candidates(candidates);
        cursor_hide();
        return 0;
    }
    cursor_hide();
    arena_draw_hall();
    for (place = 0; place < 6; place++)
        arena_draw_gladiator(place, candidates[place], 0);
    cursor_show();
    if (treasury < 10) {
        message_show("You Cannot Afford a Second Gladiator.\nYour Talents for the First are Refunded.");
        treasury = talents;
        gladiators[player_gladiator].status = 0;
        arena_release_candidates(candidates);
        return 0;
    }
    message_show("Select a Gladiator\nTo Fight Against");
    opponent_gladiator = arena_choose_gladiator(candidates);
    if (opponent_gladiator == 0xff) {
        cursor_hide();
        if (bugs_are_fixed())
            treasury = talents;
        gladiators[player_gladiator].status = 0;
        arena_release_candidates(candidates);
        return 0;
    }
    arena_release_candidates(candidates);
    cursor_hide();
    return -1;
}

/* 3:b50a - Let the player choose one of the candidates and pay for the training. Returns the number
 * of the gladiator, or NO_GLADIATOR if the player gives up. In that case the gladiator stays marked
 * as chosen, as in the original, and is never offered again, unless bugs_are_fixed. */
uint8_t arena_choose_gladiator(uint8_t candidates[6])
{
    char texts[4][25];
    Rect area;
    int16_t chosen, clicked, done, place;
    uint16_t level;
    int16_t number;
    uint8_t gladiator;

    level = clicked = done = chosen = 0;
    cursor_show();
    while (chosen == 0) {
        while (clicked == 0)
            if (click_wait()) {
                if (last_key == 27) {
                    cursor_hide();
                    return 0xff;
                }
                clicked = -1;
            }
        for (place = 0; place < 6; place++) {
            area.left = place % 3 * 106 + 7;
            area.top = place / 3 * 100 + 2;
            area.right = area.left + 91;
            area.bottom = area.top + 91;
            if (rect_contains(mouse_position.x, mouse_position.y, &area)) {
                gladiator = candidates[place];
                gladiators[gladiator].status = 1;
                candidates[place] = random_below(3) + 10;
                chosen = -1;
                break;
            }
        }
        if (chosen == 0 && mouse_button == 0)
            clicked = 0;        /* nobody is there; the original would look at the same place for ever */
        click_end();
    }
    cursor_hide();
    for (number = 0; number < 4; number++) {
        if (gladiators[gladiator].style == STYLE_ANIMAL)
            strcpy(texts[number], hunger_names[number]);
        else
            strcpy(texts[number], training_names[number]);
        training_price[2] = number + '1';
        strcat(texts[number], training_price);
        training_items[number].text = texts[number];
    }
    menu_draw(&training_menu, 1);
    cursor_show();
    while (done == 0) {
        level = menu_choose(&training_menu, level);
        switch (level) {
        default:
            if ((uint16_t)((level + 1) * 10) <= treasury) {
                gladiators[gladiator].quality = level;
                treasury -= (level + 1) * 10;
                done = -1;
            } else {
                menu_draw_item(&training_menu, level, 0);
                message_show("You Cannot Afford Such\na Well-Trained Gladiator");
            }
            break;
        case 0xff:
            done = -1;
            if (bugs_are_fixed())
                gladiators[gladiator].status = 0;
            gladiator = 0xff;
            break;
        }
    }
    return gladiator;
}
