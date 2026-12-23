#include "game.h"

/* 0:70ae - Begin a view of a province on the hidden screen. */
void landscape_show(uint8_t province)
{
    Archive archive;

    if (archive_open(7, &archive)) {
        draw_to_hidden_screen();
        landscape_draw(province, &archive);
        archive_close(&archive);
    }
}

/* 0:70de - Draw a province, or Rome instead of Italy. */
void landscape_draw(uint8_t province, Archive *archive)
{
    uint16_t weather;
    Sprite picture;

    if (province == 0) {
        if (picture_load("rome.cbm", archive, &picture)) {
            sprite_draw(&picture, 0, 0);
            picture_free(&picture);
        }
    } else {
        weather = random_below(100);
        draw_color = 11;
        if (graphics_display == 2)
            draw_color = 23;
        draw_filled(0, 0, 319, 31);
        if (clear_sky_chance[province] <= weather) {
            sky_file[3] = random_below(4) + '0';
            if (picture_load(sky_file, archive, &picture)) {
                sprite_draw(&picture, 0, 0);
                picture_free(&picture);
            }
        }
        horizon_file[5] = landscape_horizon[province] + 'A';
        if (picture_load(horizon_file, archive, &picture)) {
            sprite_draw(&picture, 0, 0);
            picture_free(&picture);
        }
        land_file[5] = province + '@';
        if (picture_load(land_file, archive, &picture)) {
            sprite_draw(&picture, 0, 31);
            picture_free(&picture);
        }
    }
    view_draw_edge();
}

/* 0:7435 - The view of Rome, without its menu. */
void rome_draw(void)
{
    landscape_show(0);
    draw_color = view_color;
    draw_filled(0, 65, 319, 199);
    view_draw_edge();
    text_color = COLOR_BLACK;
    text_draw_centered("ROME", 160, 65);
    player_status_draw();
    province_status_draw(0);
    draw_to_visible_screen();
    screen_show_area(0, 0, 319, 199);
}
