#include "game.h"

/* Not in the original. If the player wants it, every turn begins with a saved game. It has a file of its own, so it never
 * takes the place of one that the player has saved. Its content is the same as in those. */

static char autosave_name[] = "AUTOSAVE.DAT";
static bool failed_before;

static void describe(char *text)
{
    strcpy(text, "Autosave, ");
    int_to_text(absolute(275 - (int16_t)turn_number), text + text_length(text));
    strcat(text, 275 - (int16_t)turn_number <= 0 ? " AD" : " BC");
}

void autosave_write(void)
{
    char own_description[sizeof save_description];
    uint16_t size;

    if (!autosave_is_on())
        return;
    memcpy(own_description, save_description, sizeof save_description);
    memset(save_description, 0, sizeof save_description);
    describe(save_description);
    size = save_gather();
    memcpy(save_description, own_description, sizeof save_description);
    if (file_replace(autosave_name, file_buffer, size))
        failed_before = false;
    else if (!failed_before) {
        failed_before = true;                   /* once is enough */
        message_show("Autosave Failed\nCould not write file");
    }
}

/* What to show in the list of saved games; false if there is nothing to load. */
bool autosave_find(char description[49])
{
    char signature[4];
    int16_t file;
    uint16_t done;
    bool good;

    if (!autosave_is_on() || dos_open(autosave_name, &file) != 0)
        return false;
    good = dos_read(file, signature, 4, &done) == 0 && done == 4 && memcmp(signature, save_signature, 4) == 0
           && dos_read(file, description, 48, &done) == 0 && done == 48;
    description[48] = '\0';
    dos_close(file);
    return good;
}

void autosave_load(void)
{
    save_file_load(autosave_name);
}
