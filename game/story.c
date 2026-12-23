#include "game.h"

/* 0:5ae6 - Print empty lines. */
void story_skip_lines(uint16_t count)
{
    uint16_t line;

    for (line = 0; line < count; line++)
        story_print("", 0, 0);
}

/* 0:5b08 - Print a text of up to 254 characters below the last one, in as many lines as it needs.
 * `quote` is put before and after it, 0 = nothing. */
void story_print(char *text, uint16_t color, char quote)
{
    char words[258], line[62];
    char *word;
    uint16_t line_height, width;
    int16_t done;

    done = 0;
    width = 0;
    line_height = font.height + font.line_spacing - 1;
    text_color = color;
    story_rest.top = line_height + 86;
    if (quote) {
        story_quote[0] = words[0] = quote;
        strncpy(words + 1, text, 254);
        strcat(words, story_quote);
    } else
        strncpy(words, text, 256);
    word = strtok(words, " ");
    line[0] = 0;
    while (done == 0) {
        if ((uint16_t)(text_width(word) + width) > 186 || word == 0) {
            if ((uint16_t)(story_y + line_height) > 190) {
                screen_copy_area(&draw_target, &draw_target, &story_rest, 120, 86);
                story_y -= line_height;
                draw_color = menu_color;
                draw_filled(120, story_y, 305, story_y + line_height);
            }
            text_draw(line, 120, story_y);
            story_y += line_height;
            line[0] = 0;
        }
        if (word == 0)
            done = -1;
        else {
            strcat(line, word);
            strcat(line, " ");
            width = text_width(line);
            word = strtok(0, " ");
        }
    }
}

/* 0:7cdd - Tell below the text how to go on, and wait until the player has done it. */
void story_wait(void)
{
    text_color = COLOR_RED;
    text_draw_centered(continue_text, 212, 183);
    confirm_wait();
    text_color = text_erase_color;
    text_draw_centered(continue_text, 212, 183);
}
