/* The beginning and the end of the program. */
#include "pc.h"
#include "../game/game.h"

#include <SDL3/SDL_main.h>
#include <stdlib.h>

static char text_screen[400];                   /* what the game writes before there is a picture */

void text_print(const char *text, int16_t length)
{
    SDL_strlcat(text_screen, text, SDL_min(SDL_strlen(text_screen) + (size_t)length + 1, sizeof text_screen));
}

/* In DOS, the player was back at the prompt and could read why. Now the window would only be gone. */
_Noreturn void program_exit(int16_t code)
{
    enum { NOT_COMPLETE = 1, WRONG_ANSWER = 2 };

    if (*text_screen)
        window_show_message(text_screen);
    else if (code == WRONG_ANSWER)
        window_show_message("That is not the answer from the manual. Start the game again to get another question.");
    else if (code == NOT_COMPLETE)
        window_show_message("A file of the game is missing or damaged, or the PC has no memory left.");
    midi_close();
    SDL_Quit();
    exit(code);
}

/* The settings may want pictures that the player's copy does not have. Then the game has those of VGA. */
static bool find_copy(int *count, char ***words)
{
    int own_count = *count;
    char **own_words = *words;

    *words = settings_words(count, own_words);
    if (copy_look(*count, *words))
        return true;
    if (settings.graphics != GRAPHICS_VGA) {
        settings.graphics = GRAPHICS_VGA;
        *count = own_count;
        *words = settings_words(count, own_words);
        if (copy_look(*count, *words))
            return true;
    }
    return copy_ask();
}

int main(int count, char *words[])
{
    if (!instance_is_first())
        return EXIT_SUCCESS;
    settings_load();
    if (!find_copy(&count, &words))
        return EXIT_SUCCESS;
    if (!window_open()) {
        window_show_message("There is no window for the game.");
        return EXIT_FAILURE;
    }
    game_run((int16_t)count, words);
    program_exit(0);
}
