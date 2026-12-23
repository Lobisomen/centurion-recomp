#include "game.h"

/* 1:b6c4 - Show the title before the game: the story of how Rome began, the title on a map of the
 * world, and the first of the credits. A key skips all of this. The last page tells when and where
 * the game begins, and always comes. The times for the first parts are counted from the start of
 * the music. If a picture is missing, the program ends. */
void title_show(void)
{
    Sprite world = { 0 }, title_picture, story_picture;      /* the original has no first value for the map */
    Rect window;
    Archive archive;
    int16_t loaded, pressed, y;
    uint16_t line;

    pressed = 0;
    loaded = archive_open(4, &archive);
    if (loaded) {
        loaded &= picture_load("romulus.cbm", &archive, &story_picture);
        loaded &= picture_load("title.cbm", &archive, &title_picture);
        draw_to_hidden_screen();
        if (graphics_display == 2)
            archive_load_to("world.lzw", &archive, hidden_screen.pixels);
        else {
            loaded &= picture_load("world.cbm", &archive, &world);
            sprite_draw(&world, 0, 0);
            picture_free(&world);
        }
        archive_close(&archive);
        draw_to_visible_screen();
    }
    if (loaded == 0) {
        message_show("Could Not Open Data File.");
        game_quit(1);
    }
    sound_stop();
    draw_color = COLOR_BLACK;
    draw_filled(0, 0, 319, 199);
    sprite_draw(&story_picture, 0, 0);
    picture_free(&story_picture);
    timer0_start();
    sound_play(0);
    while (pressed == 0 && timer0_elapsed() < 504)
        if (key_poll())
            pressed = -1;
    if (pressed == 0) {
        text_color = 6;
        y = 5;
        for (line = 0; line < 8; line++) {
            timer_start(1);
            text_draw(title_lines[line], 5, y);
            y += font.height + font.line_spacing;
            while (pressed == 0 && timer_elapsed(1) < 144)
                if (key_poll())
                    pressed = -1;
        }
        while (pressed == 0 && timer0_elapsed() < 2664)
            if (key_poll())
                pressed = -1;
    }
    if (pressed == 0) {
        screen_show_area(0, 0, 319, 199);
        sprite_draw(&title_picture, 0, 64);
        while (pressed == 0 && timer0_elapsed() < 3024)
            if (title_key_poll())
                pressed = -1;
    }
    picture_free(&title_picture);
    if (pressed == 0) {
        screen_show_area(0, 0, 319, 199);
        title_credits_show();
    }
    draw_panel(84, 40);
    window = text_box(title_lines[8], 0, 0, 159, 99);
    text_color = COLOR_WHITE;
    text_draw_centered(title_lines[8], 159, window.top);
    timer0_start();
    while (timer0_elapsed() < 720)
        if (title_key_poll())
            break;
    title_water_set();
    sound_stop();
}

/* 1:b8e7 - Look for a key while the map is on the screen, and let its water glitter. Returns true
 * if a key was pressed. */
int16_t title_key_poll(void)
{
    if (graphics_display == 2)
        title_water_move();
    if (key_poll())
        return -1;
    return 0;
}

/* 1:b8ff - Give the water its colors as they are at first. Only VGA can change the colors. */
void title_water_set(void)
{
    uint16_t number;

    if (graphics_display == 2) {
        retrace_wait();
        for (number = 0; number < 5; number++)
            color_set(title_water_screen_colors[number], title_water_colors[number].red, title_water_colors[number].green, title_water_colors[number].blue);
    }
}

/* 1:b92e - Let the water glitter: when it is time, every color moves on by one place. Original
 * quirk: the step goes through five values, but the colors go round in the first four places only.
 * So the fifth screen color never changes, the fifth color takes the place that the first one has
 * just got, and the last step looks like the first one. With looks_are_fixed, they go round in all five. */
void title_water_move(void)
{
    uint16_t color, places = looks_are_fixed() ? 5 : 4;

    if (title_water_moved_at + 4 < timer_ticks) {
        title_water_step++;
        if (title_water_step > 4)
            title_water_step = 0;
        retrace_wait();
        for (color = 0; color < 5; color++)
            color_set(title_water_screen_colors[(int16_t)(title_water_step + color) % places], title_water_colors[color].red,
                      title_water_colors[color].green, title_water_colors[color].blue);
        title_water_moved_at = timer_ticks;
    }
}

/* 1:b9a0 - Show the first pages of the credits, before the game. Returns true if a key has ended
 * them. */
int16_t title_credits_show(void)
{
    int16_t stopped = 0;
    Credit *credit;

    draw_panel(84, 40);
    for (credit = credits; credit < &credits[11]; credit++)
        if ((stopped = credit_show(credit, 288)) == -1)
            break;
    return stopped;
}

/* 1:b9d1 - Show all the credits, at the end of the game. A key leads to the last page, which always
 * comes. */
void credits_show(void)
{
    Credit *credit;

    draw_panel(84, 40);
    for (credit = credits; credit < &credits[18]; credit++)
        if (credit_show(credit, 216) == -1)
            break;
    credit_show(&credits[18], 360);
}

/* 1:ba03 - Show one page of the credits on the panel for some ticks, and remove it again. Returns
 * true if a key was pressed, which ends the page at once. */
int16_t credit_show(Credit *credit, uint16_t ticks)
{
    Rect window;
    int16_t pressed;

    pressed = 0;
    window = text_box(text_at(credit->names), text_width(text_at(credit->heading)), 0, 159, 99);
    text_color = COLOR_BLUE;
    text_draw_centered(text_at(credit->heading), 159, 47);
    text_color = COLOR_BLACK;
    text_draw_centered(text_at(credit->names), 159, window.top);
    draw_color = menu_color;
    timer_start(1);
    while (timer_elapsed(1) < ticks)
        if (title_key_poll()) {
            pressed = -1;
            break;
        }
    draw_filled(window.left, 47, window.right, window.bottom);
    return pressed;
}
