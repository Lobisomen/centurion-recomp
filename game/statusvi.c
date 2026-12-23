#include "game.h"

/* 0:1a5c - The level for each kind of fight, next to its menu item. */
void difficulty_levels_draw(void)
{
    uint16_t x, question;

    text_color = COLOR_WHITE;
    for (x = 102, question = 0; question < 4; x += 10, question++)
        text_draw(difficulty_names[difficulty[question]], 195, x);
}

/* 0:3510 - A panel with the rank and the money. */
void player_status_draw(void)
{
    char number[34];

    draw_panel(164, 79);
    text_color = COLOR_BLACK;
    strcpy(file_buffer, "Rank: ");
    strcat(file_buffer, rank_names[rank]);
    strcat(file_buffer, "\nTalents: ");
    strcat(file_buffer, long_to_text((uint32_t)(uint16_t)treasury, number));
    text_draw(file_buffer, 171, 156);
}

/* 0:44e3 - The money changes while the panel of the player is shown. */
void player_talents_draw(uint16_t talents)
{
    draw_color = menu_color;
    text_color = COLOR_BLACK;
    text_draw_number_on_field((int32_t)talents, 211, 167, 55);
}

/* 0:450e - The same for the manpower on the panel of a province. */
void province_manpower_draw(uint16_t manpower)
{
    draw_color = menu_color;
    text_color = COLOR_BLACK;
    text_draw_number_on_field((int32_t)manpower, 225, 128, 24);
}

/* 0:6bc6 - A line in the list of all provinces. */
void province_draw_row(uint16_t province, int16_t y)
{
    uint16_t mood;

    mood = province_mood(province);
    text_draw(area_names[province], 30, y);
    text_draw(province_status_names[provinces[province].status], 96, y);
    text_draw(mood_names[mood], 142, y);
    text_draw_number_right(provinces[province].manpower, 226, y);
    text_draw_number_right(provinces[province].tribute, 281, y);
}

/* 0:6f30 - What goes into the panel for a province: its people, status, tribute, manpower and
 * courage, and the difficulty of the game. */
void province_status_draw(uint16_t province)
{
    char number[34];
    uint16_t mood;
    int16_t kind;

    mood = province_mood(province);
    strcpy(file_buffer, "The people are ");
    strcat(file_buffer, mood_names[mood]);
    text_color = COLOR_BLACK;
    text_draw_centered(file_buffer, 239, 86);
    strcpy(file_buffer, "Status: ");
    strcat(file_buffer, province_status_names[provinces[province].status]);
    strcat(file_buffer, "\nTribute: ");
    strcat(file_buffer, long_to_text(provinces[province].tribute, number));
    strcat(file_buffer, "\nManpower: ");
    strcat(file_buffer, long_to_text(provinces[province].manpower, number));
    strcat(file_buffer, "\nCourage: ");
    strcat(file_buffer, courage_names[(uint8_t)(provinces[province].morale / 25)]);
    text_draw(file_buffer, 171, 106);
    sprite_draw(mood_sprites + mood, 280, 131);
    strcpy(file_buffer, difficulty_names[difficulty[0]]);
    for (kind = 1; kind < 4; kind++)
        if (difficulty[kind] != difficulty[0])
            strcpy(file_buffer, difficulty_names[4]);
    strcat(file_buffer, " level");
    text_draw_centered(file_buffer, 239, 180);
}

/* 0:71df - The shadow of the picture at the top of a province view. */
void view_draw_edge(void)
{
    draw_color = COLOR_BLACK;
    draw_horizontal(1, 63, 319);
    draw_color = COLOR_GRAY;
    draw_horizontal(2, 64, 319);
    draw_color = view_color;
    draw_pixel(0, 63);
    draw_pixel(0, 64);
    draw_pixel(1, 64);
}
