#include "game.h"

/* 0:6594 - Show the land with its leader and the scout's report. `texts` gets everything that can
 * be said in the talks. Returns false if the archive with all this cannot be opened. */
int16_t talks_show(uint8_t province, ArchiveItem *texts)
{
    Archive archive;
    Rect behind;
    Sprite leader;
    int16_t number;

    if (archive_open(7, &archive)) {
        draw_to_hidden_screen();
        draw_color = view_color;
        draw_filled(0, 65, 319, 199);
        landscape_draw(province, &archive);
        behind.left = 159;
        behind.top = 0;
        behind.right = 254;
        behind.bottom = 65;
        screen_copy_area(&hidden_screen, &hidden_screen, &behind, 9, 80);
        leader_file[6] = province + 64;
        if (picture_load(leader_file, &archive, &leader)) {
            sprite_draw(&leader, 8, 79);
            picture_free(&leader);
        }
        talk_file[4] = province + 64;
        archive_load(talk_file, &archive, texts);
        if (province == EGYPT) {
            palace_sprites = sprites_load("love1", &archive, 0);
            queen_sprites = sprites_load("love2", &archive, 0);
        }
        talk_window_sprites = sprites_load("tab", &archive, 0);
        draw_to_visible_screen();
        screen_show_area(0, 0, 319, 64);
        draw_color = view_color;
        draw_filled(0, 65, 319, 199);
        view_draw_edge();
        text_color = COLOR_BLACK;
        text_draw_centered(area_names[province], 160, 65);
        draw_color = menu_color;
        draw_filled(117, 82, 307, 192);
        for (number = 0; number < 4; number++)
            sprite_draw(talk_window_sprites + number, 113, 79);
        scout_report_show(province, &archive);
        screen_show_area(8, 79, 103, 144);
        draw_shadow(8, 79, 103, 144);
        mouse_move_to(88, 171);
        mouse_limit_x(8, 103);
        mouse_limit_y(151, 197);
        archive_close(&archive);
        return -1;
    }
    return 0;
}

/* 0:7b7a - What a scout has found out about a province. After that, its leader appears. */
void scout_report_show(uint8_t province, Archive *archive)
{
    ArchiveItem reports;

    story_y = 86;
    if (archive_load("scout.lzw", archive, &reports)) {
        text_table_copy(file_buffer, province, &reports);
        story_print(file_buffer, COLOR_BLACK, 0);
        story_skip_lines(1);
        strcpy(file_buffer, "The wealth of ");
        strcat(file_buffer, area_names[province]);
        strcat(file_buffer, " is ");
        strcat(file_buffer, text_at(wealth_names[min(provinces[province].wealth / 40, 3)]));
        strcat(file_buffer, ", the army is ");
        strcat(file_buffer, text_at(army_size_names[(uint16_t)(provinces[province].cavalry * 3 + provinces[province].infantry) / 2500]));
        strcat(file_buffer, " and the soldiers are known for their ");
        strcat(file_buffer, army_courage_names[provinces[province].morale / 25]);
        story_print(file_buffer, COLOR_BLACK, 0);
        story_wait();
        story_skip_lines(2);
        strcpy(file_buffer, leader_names[province]);
        strcat(file_buffer, ", the leader of ");
        strcat(file_buffer, area_names[province]);
        strcat(file_buffer, ", offers a greeting:");
        story_print(file_buffer, COLOR_BLACK, 0);
        archive_item_free(&reports);
    }
}
