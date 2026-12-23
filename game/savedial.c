#include "game.h"

/* In the port, the list for loading has one more line if there is an autosave. */
enum { AUTOSAVE_SLOT = 9, LINE_HEIGHT = 10 };

/* 0:7651 - Save the game in a slot that the player chooses. */
void game_save(void)
{
    uint8_t drive = 0;
    uint16_t slot, size, error;
    int16_t file;
    uint16_t written;

    disk_message_show(save_disk_text);
    if (runs_from_floppy) {
        drive = drive_current();
        drive_select(start_drive);
    }
    slot = save_slot_choose();
    if (slot != 0xff) {
        save_name[0] = slot + '0';
        if (dos_create(save_name, &file) == 0) {
            size = save_gather();
            error = dos_write(file, file_buffer, size, &written);
            dos_close(file);
            if (error)
                message_show("Save Failed\nCould not write file");
        } else
            message_show("Save Failed\nCould not create file");
    }
    if (runs_from_floppy)
        drive_select(drive);
    disk_message_show(program_disk_text);
}

/* 0:76e6 - Go on with a saved game that the player chooses. */
void game_load(void)
{
    uint8_t drive = 0;
    int16_t slot;

    disk_message_show(save_disk_text);
    if (runs_from_floppy) {
        drive = drive_current();
        drive_select(start_drive);
    }
    slot = save_game_choose();
    if (slot == AUTOSAVE_SLOT)
        autosave_load();
    else if (slot != 0xff) {
        if (strcmp(save_slot_descriptions[slot], "") == 0)
            message_show("No saved game\nat that position");
        else {
            save_name[0] = slot + '0';
            save_file_load(save_name);
        }
    }
    if (runs_from_floppy)
        drive_select(drive);
    disk_message_show(program_disk_text);
}

/* 0:775b - Go on with a saved game. Nobody notices if reading fails: whatever the file does not
 * have stays the way it is. */
void save_file_load(char *name)
{
    int16_t file;
    uint16_t done, size;

    if (dos_open(name, &file) == 0) {
        size = save_gather();
        dos_read(file, file_buffer, size, &done);
        dos_close(file);
        save_scatter();
    } else
        message_show("Load Failed\nCould not open file");
}

/* 0:77a8 - Let the player choose where to save the game, and describe it. Returns the slot, or
 * NO_SAVE_SLOT if the player gives up. */
uint16_t save_slot_choose(void)
{
    uint16_t line;
    int16_t slot;

    slot = 0;
    save_slots_describe(save_files_find("*.csv"));
    cursor_push(CURSOR_HIDE);
    screen_save_area(0, 0, 319, 199);
    draw_to_hidden_screen();
    save_menu.title = choose_slot_text;
    menu_draw(&save_menu, MENU_IN_BOX);
    *(Rect *)&draw_target.left = save_list_area;
    text_color = COLOR_BLACK;
    for (line = 0; line < 9; line++)
        text_draw(save_slot_descriptions[line], 65, line * 10 + 63);
    draw_to_visible_screen();
    screen_show_area(0, 0, 319, 199);
    slot = menu_choose(&save_menu, slot);
    cursor_hide();
    text_color = text_erase_color;
    text_draw_centered(choose_slot_text, 160, 46);
    if (slot != 0xff)
        slot = save_edit_description(slot);
    cursor_pop();
    return slot;
}

/* 0:7876 - Ask for the description of a saved game, right in its line of the list. Returns the
 * slot, or NO_SAVE_SLOT if the player gives up. */
uint16_t save_edit_description(uint16_t slot)
{
    Point place;

    memset(save_description, 0, 48);
    strcpy(save_description, save_slot_descriptions[slot]);
    text_color = COLOR_WHITE;
    text_draw_centered(game_description_text, 160, 46);
    draw_color = menu_color;
    place.x = 65;
    place.y = slot * 10 + 63;
    text_color = COLOR_BLACK;
    if (text_edit(save_description, &place, 48, 213)) {
        if (strcmp(save_description, "") == 0)
            strcpy(save_description, "Untitled");
        return slot;
    }
    return 0xff;
}

/* 0:7914 - Let the player choose a saved game to load. Returns the slot, which can be an empty one,
 * or NO_SAVE_SLOT if the player gives up. With an autosave, it is a line longer than in the original. */
uint16_t save_game_choose(void)
{
    uint16_t number;
    int16_t slot;
    char autosave[49];
    MenuItem items[AUTOSAVE_SLOT + 1];
    Menu longer, *menu = &save_menu;

    slot = 0;
    save_slots_describe(save_files_find("*.csv"));
    cursor_push(CURSOR_HIDE);
    screen_save_area(0, 0, 319, 199);
    draw_to_hidden_screen();
    save_menu.title = choose_game_text;
    if (autosave_find(autosave)) {
        memcpy(items, save_menu.items, AUTOSAVE_SLOT * sizeof *items);
        items[AUTOSAVE_SLOT] = items[AUTOSAVE_SLOT - 1];
        items[AUTOSAVE_SLOT].text = "0 - ";
        items[AUTOSAVE_SLOT].hotkey = '0';
        items[AUTOSAVE_SLOT].area.top += LINE_HEIGHT;
        items[AUTOSAVE_SLOT].area.bottom += LINE_HEIGHT;
        longer = save_menu;
        longer.items = items;
        longer.item_count++;
        longer.bottom += LINE_HEIGHT;
        menu = &longer;
    }
    menu_draw(menu, MENU_IN_BOX);
    *(Rect *)&draw_target.left = save_list_area;
    if (menu == &longer)
        draw_target.bottom += LINE_HEIGHT;
    text_color = COLOR_BLACK;
    for (number = 0; number < 9; number++)
        text_draw(save_slot_descriptions[number], 65, number * 10 + 63);
    if (menu == &longer)
        text_draw(autosave, 65, AUTOSAVE_SLOT * LINE_HEIGHT + 63);
    draw_to_visible_screen();
    screen_show_area(0, 0, 319, 199);
    slot = menu_choose(menu, slot);
    cursor_pop();
    return slot;
}

/* 0:7b42 - Ask for another disk, if the game runs from floppy disks. The name of the drive where it
 * was started comes after the text. */
void disk_message_show(char *text)
{
    if (runs_from_floppy) {
        strcpy(file_buffer, text);
        disk_name[0] = start_drive + 'A';
        strcat(file_buffer, disk_name);
        message_show(file_buffer);
    }
}
