#include "game.h"

/* 4:b1c0 - One step of the race: draw the track, let every chariot drive on, and show the picture.
 * The player's chariot stays where it is on the screen, and the track moves. A Tandy draws right on
 * the screen that comes next; chariot_race_run shows it. */
void race_step(void)
{
    uint16_t on_the_way;
    int16_t chariot;
    int16_t old_y;
    uint16_t moved;
    uint8_t pace;

    others_in_view = 0;
    race_clock++;
    draw_color = COLOR_LIGHT_GRAY;
    if (graphics_display == 2)
        draw_color = 17;
    if (graphics_display != 6)
        draw_to_hidden_screen();
    draw_filled(0, 61, 319, 170);
    for (chariot = 0; chariot < 4; chariot++) {
        if (graphics_display == 6)
            draw_pixel(track_map[track_positions[chariot].shown].x, track_map[track_positions[chariot].shown].y);
        track_positions[chariot].shown = track_positions[chariot].now;
    }
    *(Rect *)&draw_target.left = track_area;
    track_marks_draw(-1);
    for (chariot = 0; chariot < 4; chariot++)
        if (chariots[chariot].racing) {
            chariot_find_contacts(chariot);
            if (chariot_contacts[4][0] == 0)
                pace = chariots[chariot].pace;
            else
                pace = min(chariots[chariot].pace, chariots[chariot_contacts[4][0] & 15].pace);
            if (chariot_contacts[5][0])
                pace = max(pace, chariots[chariot_contacts[5][0] & 15].pace);
            chariots[chariot].distance += pace;
            moved = chariots[chariot].distance / 75 - track_positions[chariot].now;
            track_positions[chariot].now += moved;
            if (track_positions[chariot].now >= 368) {
                chariots[chariot].distance -= 27600;
                track_positions[chariot].now -= 368;
                chariots[chariot].laps++;
                if (chariots[chariot].laps > laps_driven) {
                    laps_changed = -1;
                    laps_driven++;
                    if (laps_driven == 2) {
                        *(Rect *)&draw_target.left = whole_screen;
                        draw_color = COLOR_WHITE;
                        draw_pixel_line(120, 22, 120, 28);
                        *(Rect *)&draw_target.left = track_area;
                    }
                }
            }
            if (chariots[chariot].laps == 3 && chariots[chariot].shown_action != 7) {
                chariots[chariot].shown_action = 7;
                finish_times[chariot] = race_clock;
            }
            old_y = chariot_positions[chariot].y;
            chariot_in_view = chariot_scroll(chariot);
            if (chariot != 3) {
                others_in_view |= chariot_in_view;
                if (chariot_in_view == 0 && chariots[3].shown_action == 5) {
                    chariots[chariot].shown_action = chariots[chariot].action = 7;
                    chariots[chariot].racing = 0;
                }
            }
            if (chariots[chariot].shown_action == 5)
                wreck_move(chariot);
            if (chariots[chariot].racing)
                chariot_act(chariot, old_y);
        }
    *(Rect *)&draw_target.left = whole_screen;
    if (graphics_display != 6) {
        draw_to_visible_screen();
        screen_show_area(track_area.left, track_area.top, track_area.right, track_area.bottom);
        screen_show_area(104, 22, 275, 39);
    }
    on_the_way = 0;
    for (chariot = 0; chariot < 4; chariot++)
        if (chariots[chariot].racing && chariots[chariot].laps != 3) {
            on_the_way++;
            draw_color = driver_box_colors[chariot];
            draw_pixel(track_map[track_positions[chariot].now].x, track_map[track_positions[chariot].now].y);
        }
    if (chariots[3].racing && chariots[3].shown_action != 7) {
        if (on_the_way == 1 && chariots[3].shown_action != 5 && chariots[3].shown_action != 11) {
            race_over = -1;
            finish_times[3] = race_clock + 1;
        }
    } else
        race_over = -1;
}

/* 4:b6fb - One step of a chariot that has crashed. The horses run on and drag the driver along.
 * They swerve for 24 steps, and then they keep to the right. Who cannot be seen any more is out of
 * the race. As soon as the player's wreck is alone on the screen, the race ends for everybody, and
 * two men come for the driver. Original quirk: while horses swerve, the speed of the player's
 * chariot decides whether they get slower or faster, whoever has crashed. With bugs_are_fixed, it is
 * their own speed. The others can run into them, so this is more than a matter of looks. */
void wreck_move(uint16_t chariot)
{
    uint16_t number;

    chariot_nodes[chariot]->next->next->visible = 0;
    chariot_nodes[chariot]->next->next->next->visible = -1;
    if (chariot_in_view == 0) {
        chariots[chariot].shown_action = chariots[chariot].action = 7;
        chariots[chariot].racing = 0;
    }
    chariots[chariot].wreck_age++;
    if (chariots[chariot].wreck_age < 24) {
        if (chariots[bugs_are_fixed() ? chariot : 3].speed > 70)
            chariot_slow_down(chariot);
        else
            chariot_speed_up(chariot, random_below(10) + 10);
        if (random_below(2) == 0)
            chariots[chariot].action = 9;
        else
            chariots[chariot].action = 10;
    } else {
        if (chariot == 3) {
            if (others_in_view == 0) {
                for (number = 0; number < 4; number++)
                    chariots[number].racing = 0;
                chariot_nodes[3]->next->next->next->visible = 0;
                medics_play();
                return;
            }
            if ((chariots[chariot].wreck_age > 48 && chariots[chariot].speed > chariots[chariot].max_speed) || chariots[chariot].speed > 70)
                chariot_slow_down(chariot);
        } else if (chariots[chariot].max_speed / 3 < chariots[chariot].speed)
            chariot_slow_down(chariot);
        chariots[chariot].action = 10;
    }
}
