#include "game.h"

/* 5:be1e - Load the battle, show its opening picture and put the ships to their starting positions.
 * Returns false if something is missing. */
int16_t naval_battle_open(void)
{
    sound_stop();
    sound_free(1);
    if (naval_files_load()) {
        naval_opening_show();
        naval_battle_reset();
        return -1;
    }
    return 0;
}

/* 5:bf79 - Load the files for the battle. The opening picture appears first, and the rest is loaded
 * while the player looks at it. Returns false if something is missing; the opening picture, the
 * flag and the sounds do not count. Original quirk: what was loaded before a failure is not freed.
 * The second archive is opened even if the first one is missing, and then it stays open. */
int16_t naval_files_load(void)
{
    int16_t complete;
    uint16_t number, offset;
    Archive archive;
    ArchiveItem shapes;

    complete = archive_open(9, &archive);
    if (complete) {
        if (graphics_display == 2)
            archive_load_to("galleys.lzw", &archive, hidden_screen.pixels);
        oar_sprites[0] = sprites_load("oars1", &archive, 0);
        oar_sprites[1] = sprites_load("oars2", &archive, 0);
        archive_close(&archive);
    }
    if (complete &= archive_open(8, &archive)) {
        if (graphics_display != 2) {
            picture_load("galleys.cbm", &archive, &ceremony_picture);
            draw_to_hidden_screen();
            sprite_draw(&ceremony_picture, 0, 0);
            draw_to_visible_screen();
            picture_free(&ceremony_picture);
        }
        screen_show_area(0, 0, 319, 199);
        missile_sprites = sprites_load("bombs", &archive, 0);
        smoke_sprites = sprites_load("smok", &archive, 0);
        ship_sprites[0] = sprites_load(ship_files[ship_type[0]], &archive, 0);
        if (ship_type[1] != ship_type[0])
            ship_sprites[1] = sprites_load(ship_files[ship_type[1]], &archive, 0);
        else
            ship_sprites[1] = ship_sprites[0];
        if (ship_sprites[0] == 0 || ship_sprites[1] == 0 || missile_sprites == 0 || oar_sprites[0] == 0 || oar_sprites[1] == 0
            || smoke_sprites == 0)
            complete = 0;
        if (archive_load("collide.lzw", &archive, &shapes))
            for (number = offset = 0; number < 5; number++) {
                *shape_places[number] = shapes.data + offset;
                offset += shape_sizes[number];
            }
        else
            complete = 0;
        flag_sprites = sprites_load("flag", &archive, 0);
        archive_close(&archive);
    }
    for (number = 1; number < 5; number++)
        sound_load(speed_sounds[number]);
    sound_play(13);
    return complete;
}

/* 5:c12e - Show the opening picture until the player presses a key or a mouse button. The water
 * glitters, and a flag waves. Without the pictures of the flag, the original draws something from
 * unrelated memory; here its place stays empty. */
void naval_opening_show(void)
{
    uint16_t picture = 0, sky;

    if (graphics_display == 2)
        sky = 128;
    else
        sky = 11;
    timer0_start();
    screen_flip();
    mouse_poll();
    while (key_poll() == 0 && mouse_button == 0) {
        if (graphics_display == 2)
            water_colors_move();
        if (timer0_elapsed() > 3) {
            timer0_start();
            draw_color = sky;
            draw_filled(38, 2, 68, 15);
            picture++;
            if (picture > 3)
                picture = 0;
            sprite_draw(flag_sprites + picture, 38, 5);
            screen_flip();
        }
        mouse_poll();
    }
    screen_save_scene();
    screen_flip_end();
    sprites_free(flag_sprites);
}

/* 5:c33b - Free the pictures of the duel and the shapes of the ships. */
void naval_pictures_free(void)
{
    if (ship_sprites[1] != ship_sprites[0])
        sprites_free(ship_sprites[1]);
    sprites_free(ship_sprites[0]);
    sprites_free(oar_sprites[0]);
    sprites_free(oar_sprites[1]);
    sprites_free(missile_sprites);
    sprites_free(smoke_sprites);
    heap_free(*shape_places[0]);
}

/* 5:c378 */
void naval_sounds_free(void)
{
    uint16_t speed;

    sound_stop();
    for (speed = 1; speed < 5; speed++)
        sound_free(speed_sounds[speed]);
}
