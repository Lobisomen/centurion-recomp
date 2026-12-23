#include "game.h"

/* The names of some files are only right after this. */
static void archive_names_unlock(void)
{
    uint16_t number, letter;

    for (letter = 0; letter < (uint16_t)text_length(archive_key); letter++)
        archive_key[letter] ^= 0x47;
    for (number = 0; number < 7; number++)
        for (letter = 0; letter < locked_name_lengths[number]; letter++)
            locked_archive_names[number][letter] ^= archive_key[letter];
    memset(archive_key, 0xea, (uint16_t)text_length(archive_key));
    for (number = 0; number < 6; number++)
        locked_archive_names[number][0] = graphics_display == 2 ? 'm' : 'e';
}

/* 1:b496 - Ask for the name of a random place from the printed manual. The player can answer three
 * times. Returns true after the right answer, and only then can the game find its files. If the
 * list of places cannot be loaded, the result is false as well. The original does not clear the
 * byte behind the longest answer that can be typed, 20 letters, which may then go on with whatever
 * is in memory there. Here it always ends. It is wrong either way, because no name is that long.
 * The port can also skip the question, as if the answer had been right. */
int16_t manual_question_ask(void)
{
    char text[66], name[22], answer[22];
    ArchiveItem list;
    Archive archive;
    Point place;
    int16_t right;
    ManualPlace *places;
    uint16_t detail, kind, number, attempt;

    if (question_is_skipped()) {
        archive_names_unlock();
        return -1;
    }
    right = 0;
    if (archive_open(3, &archive)) {
        if (archive_load("places.lzw", &archive, &list)) {
            places = (ManualPlace *)list.data;
            memset(answer, 0, sizeof answer);
            number = random_below(66);
            kind = places[number].kind & 15;
            detail = places[number].kind >> 4;
            draw_box(70, 70, 240, 130, menu_color);
            strcpy(text, "What is the ");
            strcat(text, place_detail_names[detail]);
            strcat(text, place_kind_names[kind]);
            strcat(text, " in the\nprovince of ");
            strcat(text, area_names[places[number].province]);
            strcat(text, "?");
            text_draw_centered(text, 155, 80);
            text_color = COLOR_WHITE;
            place.x = 97;
            place.y = 112;
            for (attempt = 0; attempt < 3; attempt++) {
                draw_color = COLOR_GRAY;
                draw_filled(95, 110, 215, font.height + 114);
                text_erase(answer);
                if (text_edit(answer, &place, 20, 120)) {
                    text_to_upper(answer);
                    strcpy(name, places[number].name);
                    text_to_upper(name);
                    if (strcmp(answer, name) == 0) {
                        right = -1;
                        archive_names_unlock();
                        break;
                    }
                }
            }
            free(places);
        }
        archive_close(&archive);
    }
    return right;
}
