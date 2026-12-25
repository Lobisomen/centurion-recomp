#include "game.h"

/* 0:1a89 - Show the menu, and do what the player chooses. Returns true if the player wants to stop
 * playing. Whatever is drawn here stays on the screen; the caller has to show the map again. */
int16_t game_menu_choose(void)
{
    int16_t quit, done;
    uint16_t level, fight;

    cursor_push(0);
    done = quit = 0;
    screen_save_area(0, 0, 319, 199);
    menu_draw(&game_menu, 2);
    if (mouse_present)
        cursor_show();
    switch (menu_choose(&game_menu, 0)) {
    case 0:
        game_save();
        break;
    case 1:
        game_load();
        break;
    case 2:
        game_start_over();
        break;
    case 3:
        screen_show_area(game_menu.area.left, game_menu.area.top, game_menu.area.right, game_menu.area.bottom);
        strcpy(file_buffer, "CENTURION\nDefender of Rome\nby Kellyn Beck and Bits of Magic\n\nCopyright @ 1990, Kellyn Beck and\nBits of Magic. All Rights Reserved.\n");
        strcat(file_buffer, "Version 1.00B 5/29/90");
        message_show(file_buffer);
        break;
    case 4:
        menu_draw(&difficulty_menu, 2);
        level = difficulty[0];
        for (fight = 1; fight < 4; fight++)
            if (difficulty[fight] != difficulty[0])
                level = 4;
        menu_draw_item(&difficulty_menu, level, -1);
        while (done == 0) {
            level = menu_choose(&difficulty_menu, level);
            switch (level) {
            default:
                for (fight = 0; fight < 4; fight++)
                    difficulty[fight] = level;
                done = -1;
                break;
            case 5:
            case 0xff:
                done = -1;
                break;
            case 4:
                difficulty_tune();
                menu_draw(&difficulty_menu, 2);
                level = difficulty[0];
                for (fight = 1; fight < 4; fight++)
                    if (difficulty[fight] != difficulty[0])
                        level = 4;
                menu_draw_item(&difficulty_menu, level, -1);
                break;
            }
        }
        break;
    case 5:
        if (question_ask("Really Quit?"))
            quit = -1;
        break;
    }
    cursor_pop();
    return quit;
}
