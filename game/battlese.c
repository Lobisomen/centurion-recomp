#include "game.h"

/* 2:bbc7 - Load all pictures for a battle in a province. For EGA and Tandy, or if the battlefield
 * cannot be put together, a background that is ready-made takes its place. False if something is
 * missing. */
int16_t battle_pictures_load(uint16_t province)
{
    Sprite picture;
    Archive archive;
    int16_t loaded, missing = 0;
    uint16_t file, background;
    Sprite *sprites;

    battle_terrain = provinces[province].terrain;
    if (graphics_display == 2) {
        missing = 0;
        if (archive_open(2, &archive)) {
            draw_to_hidden_screen();
            if (battle_terrain == 1) {
                if (picture_load("desert.cbm", &archive, &picture)) {
                    sprite_draw(&picture, 0, 0);
                    picture_free(&picture);
                } else
                    missing = -1;
            } else {
                if (picture_load("battlenw.cbm", &archive, &picture)) {
                    sprite_draw(&picture, 0, 0);
                    picture_free(&picture);
                    if (picture_load("water.cbm", &archive, &picture)) {
                        sprite_draw(&picture, 0, 0);
                        picture_free(&picture);
                    } else
                        missing = -1;
                } else
                    missing = -1;
            }
            archive_close(&archive);
            draw_to_visible_screen();
            backgrounds[battle_terrain + 1].pixels = background_memory;
            backgrounds[battle_terrain + 1].row_bytes = 320;
            backgrounds[battle_terrain + 1].height = 200;
            surface_grab(&hidden_screen, &battle_place, &backgrounds[battle_terrain + 1]);
            background_files[0].loaded = 0;
        } else
            missing = -1;
    }
    loaded = archive_open(2, &archive);
    if (loaded) {
        if ((enemy_army.nation >= 11 && enemy_army.nation <= 14) || (enemy_army.nation >= 23 && enemy_army.nation <= 26)) {
            battle_pictures[3].name[0] = battle_pictures[1].name[0] = 'b';
            battle_sound = 10;
            battle_start_sound = 9;
        } else {
            battle_sound = 12;
            battle_start_sound = 11;
        }
        for (file = 0; file < 7; file++) {
            enemy_colors[4] = uniform_colors[enemy_army.nation];
            battle_pictures[file].sprites = sprites = sprites_load(battle_pictures[file].name, &archive, battle_pictures[file].colors);
            if (sprites == 0)
                loaded = 0;
        }
        if (missing || graphics_display != 2) {
            background = 1;
            if (battle_terrain)
                background = 2;
            loaded &= background_load(background, &archive);
        }
        archive_close(&archive);
        battle_pictures[3].name[0] = battle_pictures[1].name[0] = 'r';
    }
    return loaded;
}

/* 2:bd78 - Free the pictures of the units. */
void battle_pictures_free(void)
{
    uint16_t number;
    Sprite *sprites;

    for (number = 0; number < 7; number++) {
        sprites = battle_pictures[number].sprites;
        if (sprites) {
            sprites_free(sprites);
            battle_pictures[number].sprites = 0;
        }
    }
}

/* 2:be6c - Get everything ready for a battle against `enemy_army`: load it, set up both armies on
 * the empty `battle_map`, and let the player choose a formation and a plan. False if there will be
 * no battle, because the player has pressed Escape in a menu or something is missing. If the file
 * with the orders is missing, the original goes on with unrelated memory. The same happens when it
 * looks for the chances of an army without any men, which counts as a small one here. */
int16_t battle_prepare(uint16_t province, uint16_t legion)
{
    ArchiveItem orders;
    Archive archive;
    uint8_t *chances;
    uint16_t number, sum, roll;
    uint8_t tactics, size;

    enemy_formation = 255;
    for (number = sum = 0; number < 19; number++)
        battle_map_block(18 - number, number);
    for (number = 0; number < 24; number++) {
        battle_map_block(number, number + 23);
        battle_map_block(43 - number, 23 - number);
    }
    for (number = 0; number < 20; number++)
        battle_map_block(number + 24, 47 - number);
    for (number = 19; number <= 21; number++)
        battle_map_block(0, number);
    battle_map_block(19, 0);
    if (battle_pictures_load(province) == 0) {
        battle_pictures_free();
        return 0;
    }
    sound_load(battle_start_sound);
    sound_load(battle_sound);
    if (archive_open(2, &archive)) {
        archive_load("tactics.lzw", &archive, &orders);
        battle_plan_orders = orders.data;
        archive_close(&archive);
    }
    battle_draw_background();
    screen_save_area(0, 0, 319, 199);
    cursor_hide();
    menu_draw(&formation_menu, 2);
    if (battle_armies_create(legion) == 0) {
        battle_pictures_free();
        sound_free(battle_start_sound);
        sound_free(battle_sound);
        archive_item_free(&orders);
        return 0;
    }
    tactics = provinces[enemy_army.nation].tactics;
    size = (enemy_unit_count - 2) / 4;
    roll = random_below(100);
    /* formation_chances[tactics][size]. It has room for armies of up to 17 units, and rebels can have more. Then the
     * original reads what comes next in its memory, so this does the same, in the copy of that memory. */
    chances = (uint8_t *)text_at(0x77F0) + (tactics * 4 + size) * 5;
    do {
        enemy_formation++;
        sum += chances[enemy_formation];
    } while (sum <= roll);
    roman_formation = menu_choose(&formation_menu, 0);
    if (roman_formation == 255) {
        sound_free(battle_start_sound);
        sound_free(battle_sound);
        battle_pictures_free();
        heap_free(battle_units);
        heap_free(battle_strength_left);
        archive_item_free(&orders);
        return 0;
    }
    battle_side_form_up(2, 0, roman_formation);
    battle_side_form_up(0, 1, enemy_formation);
    screen_show_area(0, 0, 319, 199);
    battle_draw();
    screen_save_area(0, 0, 319, 199);
    for (number = 0; number < 4; number++)
        battle_plan_menu.items[number].text = text_at(battle_plans[roman_formation][number].name);
    chances = enemy_plan_chances[tactics][enemy_formation];
    if (chances) {
        roll = random_below(100);
        sum = 0;
        enemy_plan = 255;
        do {
            enemy_plan++;
            sum += chances[roman_formation * 5 + enemy_plan];
        } while (sum <= roll);
    } else
        enemy_plan = random_below(4);
    enemy_charges_later = battle_plans[enemy_formation][enemy_plan].charges_later;
    menu_draw(&battle_plan_menu, 2);
    roman_plan = menu_choose(&battle_plan_menu, 0);
    if (roman_plan == 255) {
        sound_free(battle_start_sound);
        sound_free(battle_sound);
        battle_pictures_free();
        heap_free(battle_units);
        heap_free(battle_strength_left);
        archive_item_free(&orders);
        return 0;
    }
    screen_show_area(0, 0, 319, 199);
    battle_side_give_orders(0, &battle_plans[roman_formation][roman_plan]);
    battle_side_give_orders(1, &battle_plans[enemy_formation][enemy_plan]);
    archive_item_free(&orders);
    return -1;
}

/* 2:c183 - Divide a legion and `enemy_army` into units. A legion has 12 cohorts, or fewer if they
 * would be too small. At the easier levels, the player gets fewer but stronger ones. False if there
 * is not enough memory. */
int16_t battle_armies_create(uint16_t legion)
{
    uint16_t cohort, least;
    uint8_t morale;

    least = cohort_minimum[difficulty[0]];
    cohort = (uint16_t)(legions[legion].infantry + 11) / 12;
    if (cohort < least)
        cohort = least;
    if (cohort > 500)
        cohort = 500;
    enemy_unit_count = (enemy_army.elephants + 19) / 20 + 1;
    enemy_unit_count += (uint16_t)(enemy_army.cavalry + 149) / 150;
    enemy_unit_count += (uint16_t)(enemy_army.infantry + 499) / 500;
    roman_unit_count = (uint16_t)(legions[legion].cavalry + 149) / 150 + 1;
    roman_unit_count += (uint16_t)(legions[legion].infantry + cohort - 1) / cohort;
    battle_unit_count = roman_unit_count + enemy_unit_count + 1;
    battle_units = heap_reserve_cleared(battle_unit_count, 18);
    if (battle_units == 0)
        return 0;
    battle_strength_left = heap_reserve_cleared(battle_unit_count, 2);
    if (battle_strength_left == 0) {
        heap_free(battle_units);
        return 0;
    }
    battle_next_unit = 1;
    morale = legions[legion].morale;
    battle_units_add(legions[legion].cavalry, 150, 0, 3, 0, morale);
    battle_units_add(legions[legion].infantry, cohort, 2, 3, 0, morale);
    battle_commander_unit = battle_next_unit;
    battle_units_add(5, 5, 3, 3, 0, morale);
    battle_units_add(enemy_army.elephants, 20, 1, 1, 1, morale = enemy_army.morale);
    battle_units_add(enemy_army.cavalry, 150, 0, 1, 1, morale);
    battle_units_add(enemy_army.infantry, 500, 2, 1, 1, morale);
    battle_units_add(5, 5, 3, 1, 1, morale);
    unit_box_begin();
    return -1;
}
