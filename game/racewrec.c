#include "game.h"

/* 4:d768 - The end of the race for a player whose chariot has crashed: two men with a stretcher
 * come for the driver. Half of the time they carry the driver away. Otherwise they drop the driver
 * again and leave with the empty stretcher. Escape ends the scene. */
void medics_play(void)
{
    int16_t step, steps, speed, stop, carried, count, first;
    uint8_t *pictures;
    FrameOffset *offsets;
    Point men, place, horses;

    stop = 0;
    sound_stop();
    if (random_below(2)) {
        offsets = medics_drop_offsets;
        pictures = medics_drop_pictures;
        count = 28;
        carried = first = 0;
    } else {
        offsets = medics_carry_offsets;
        pictures = medics_carry_pictures;
        count = 26;
        first = 25;
        carried = -1;
    }
    horses = chariot_positions[3];
    place.x = chariot_positions[3].x + 9;
    place.y = chariot_positions[3].y + 29;
    *(Rect *)&draw_target.left = track_area;
    *(Rect *)&hidden_screen.left = track_area;
    *(Rect *)&visible_screen.left = track_area;
    speed = chariots[3].speed * 8 / 75;
    steps = (170 - place.y) / 2 + 15;
    men.x = place.x - steps * 2 - 19;
    men.y = place.y + (steps + 6) * 2;
    keys_clear();
    for (step = 0; step < steps; step++) {
        timer0_start();
        draw_to_hidden_screen();
        track_draw();
        if (horses.y >= -22)
            sprite_tree_draw(chariot_nodes[3], horses.x, horses.y -= speed);
        sprite_draw(medic_sprites + 29, place.x + 14, place.y + 6);
        sprite_draw(medic_sprites + (step & 1), men.x, men.y);
        men.x += 2;
        men.y -= 2;
        if (key_poll() == 27) {
            stop = -1;
            break;
        }
        while (timer0_elapsed() < 7)
            ;
        draw_to_visible_screen();
        screen_show_area(track_area.left, track_area.top, track_area.right, track_area.bottom);
    }
    if (stop == 0)
        for (step = 0; step < count; step++) {
            timer0_start();
            draw_to_hidden_screen();
            track_draw();
            if (step <= 7)
                sprite_draw(medic_sprites + 29, place.x + 14, place.y + 6);
            if (carried == 0 && step > 19)
                sprite_draw(medic_sprites + 29, place.x - 9, place.y + 7);
            sprite_draw(medic_sprites + pictures[step], offsets[step].x + place.x, offsets[step].y + place.y);
            if (key_poll() == 27) {
                stop = -1;
                break;
            }
            while (timer0_elapsed() < 7)
                ;
            draw_to_visible_screen();
            screen_show_area(track_area.left, track_area.top, track_area.right, track_area.bottom);
        }
    men.x += 27;
    men.y -= 18;
    if (carried) {
        men.x += 9;
        men.y -= 2;
    }
    step = 0;
    while (stop == 0) {
        if (men.x >= 319 || men.y <= 21)
            break;
        step++;
        timer0_start();
        draw_to_hidden_screen();
        track_draw();
        if (carried == 0)
            sprite_draw(medic_sprites + 29, place.x - 9, place.y + 7);
        sprite_draw(medic_sprites + ((step & 1) + first), men.x, men.y);
        men.x += 2;
        men.y -= 2;
        if (key_poll() == 27)
            stop = -1;
        while (timer0_elapsed() < 7)
            ;
        draw_to_visible_screen();
        screen_show_area(track_area.left, track_area.top, track_area.right, track_area.bottom);
    }
    draw_to_visible_screen();
    track_draw();
    *(Rect *)&draw_target.left = whole_screen;
    *(Rect *)&hidden_screen.left = whole_screen;
    *(Rect *)&visible_screen.left = whole_screen;
    keys_clear();
}
