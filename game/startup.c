#include "game.h"

/* 0:7dd6 - Show the graphics mode for the display. If there is no display for the game, the program
 * ends, and also if another program uses the memory that a Tandy needs. */
void graphics_start(void)
{
    graphics_display = graphics_by_display[display_kind >> 1];
    if (graphics_display == 0) {
        text_print(display_problem_names[display_problem], text_length(display_problem_names[display_problem]));
        text_print(" not supported", 14);
        program_exit(1);
    }
    if (tandy_pages_reserve()) {
        text_print("Remove TSRs: can't allocate high mem\n\r", 38);
        program_exit(2);
    }
    letter_sprite.pixels = malloc(graphics_display == 4 ? 160 : 128);
    if (letter_sprite.pixels == 0) {
        text_print("No mem for char_BM\n\r", 20);
        program_exit(2);
    }
    show_visible_screen();
    draw_target = visible_screen;
}

/* 1:b110 - Choose the sound driver. Then look at the words behind the name of the program, which
 * count more than what the game has found out: the kind of display or sound card, or that the mouse
 * should not be used. */
void options_read(int16_t count, char *words[])
{
    int16_t number, option;

    if (display_kind == 6)
        sound_driver_number = 20;
    if (adlib_detect())
        sound_driver_number = 18;
    if (count > 1)
        for (number = 1; number < count; number++) {
            if (strcmp(words[number], "k") == 0)
                mouse_present = 0;
            option = 0;
            do {
                if (strcmp(words[number], display_option_names[option]) == 0)
                    display_kind = display_option_kinds[option];
                option++;
            } while (option < 5);
            for (option = 0; option < 8; option++)
                if (strcmp(words[number], sound_option_names[option]) == 0)
                    sound_driver_number = sound_option_drivers[option];
        }
}

/* 1:b1ba - Everything before the first turn, with the title. Returns false if files or memory are
 * missing. */
int16_t game_prepare(void)
{
    int16_t result = -1, fleet;
    uint16_t number;
    Sprite *sprites;
    Archive archive;
    ArchiveItem colors;

    timer_install();
    font = normal_font;
    draw_to_visible_screen();
    if (manual_question_ask() == 0)
        game_quit(2);
    draw_color = COLOR_BLACK;
    draw_filled(0, 0, 319, 199);
    if (mouse_present) {
        if (mouse_reset() == 0)
            mouse_present = 0;
        else
            continue_text = "Click to continue";
    }
    hidden_screen_reserve();
    if (result &= archive_open(3, &archive)) {
        if (graphics_display == 2) {
            archive_load("cmap.bin", &archive, &colors);
            colors_load(colors.data);
            archive_item_free(&colors);
            view_color = 0x74;
            menu_color = 0x1a;
            text_erase_color = 0x10c;
            panel_file_name[0] = 'm';
        } else
            panel_file_name[0] = 'e';
        panel_frame = sprites_load(panel_file_name, &archive, 0);
        sound_driver_load();
        sound_load(0);
        archive_close(&archive);
    }
    title_show();
    sound_free(0);
    if (result &= archive_open(4, &archive)) {
        sprites = sprites_load("init", &archive, 0);
        for (number = 0; number < 14; number++)
            *sprite_places[number] = &sprites[number];
        mood_sprites = sprites_load("init2", &archive, 0);
        archive_close(&archive);
    }
    result &= cursor_reserve_background();
    mouse_move_to(160, 100);
    cursor_set_shape(pointer_sprite);
    switch (graphics_display) {
    case 2:
        background_memory = large_block_reserve(4000);
        break;
    case 4:
        background_memory = 0;
        for (number = 0; number < 5; number++)
            background_files[number].memory_chain = number;
        break;
    case 6:
        background_memory = large_block_reserve(2000);
        break;
    }
    if (archive_open(5, &archive)) {
        background_load(0, &archive);
        archive_close(&archive);
    }
    for (fleet = 3; fleet < 6; fleet++)
        foreign_fleet_man(fleet);
    return result;
}

/* 1:b386 - A second screen of the same kind, on which most pictures are put together. Only VGA
 * needs normal memory for it; see screen.h. */
void hidden_screen_reserve(void)
{
    hidden_screen = visible_screen;
    switch (graphics_display) {
    case 2:
        hidden_screen.pixels = large_block_reserve(4000);
        break;
    case 4:
        hidden_screen.pixels = visible_screen.pixels + 0x2000;
        break;
    }
}
