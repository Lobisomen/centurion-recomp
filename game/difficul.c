#include "game.h"

/* 0:19ba - Let the player set the difficulty of one kind of fight after the other, until the menu
 * is left. */
void difficulty_tune(void)
{
    uint16_t fight, level, kind;
    int16_t done;

    done = fight = 0;
    menu_draw(&fight_menu, 2);
    difficulty_levels_draw();
    while (done == 0) {
        fight = menu_choose(&fight_menu, fight);
        switch (fight) {
        case 4:
        case 255:
            done = -1;
            break;
        default:
            kind = fight;
            strcpy(fight_level_title, fight_menu.items[fight].text);
            strcat(fight_level_title, " Difficulty Menu");
            menu_draw(&fight_level_menu, 2);
            level = difficulty[fight];
            menu_draw_item(&fight_level_menu, level, -1);
            level = menu_choose(&fight_level_menu, level);
            if (level < 4)
                difficulty[kind] = level;
            menu_draw(&fight_menu, 2);
            difficulty_levels_draw();
            break;
        }
    }
}
