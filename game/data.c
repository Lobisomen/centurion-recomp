#include "game.h"

uint32_t timer_ticks;
uint32_t timer_started_at[16];
uint8_t driver_sound_on;
uint8_t arrows_held;
uint8_t arrow_last;
uint8_t shift_keys;
uint8_t arrow_repeats;
uint8_t arrow_bits[11];
uint16_t mouse_button;
uint16_t mouse_click_count;
Point mouse_position;
int16_t mouse_present;
Rect mouse_limits;
uint16_t random_state[2];
char *rebellion_words[6];
char *rebels_words[3];
char *revolt_words[3];
char no_data_memory_text[16];
char no_dos_memory_text[15];
BackgroundFile background_files[5];
uint32_t archive_signature;
char *disk_names[3];
char *archive_names[10];
uint8_t archive_disks[10][2];
char *difficulty_names[5];
uint8_t difficulty[4];
Menu game_menu;
Menu difficulty_menu;
Menu fight_menu;
Menu fight_level_menu;
Point cursor_position;
Sprite *cursor_shape;
uint16_t cursor_visible;
uint8_t cursor_stack_count;
uint16_t two_floppy_drives;
uint16_t runs_from_floppy;
char *program_file_name;
int8_t games_chance[2];
uint8_t games_province;
uint16_t games_wanted[2];
uint16_t event_happened[19];
EventEffect event_effects[19];
char *event_words[6];
char *event_texts[19];
char *fleet_names[7];
Fleet fleets[7];
MenuItem ship_type_items[4];
MenuItem fleet_items[4];                 /* OK, Cancel, one more, one less; the last two are not part of fleet_menu at first */
Menu fleet_menu;
Menu ship_type_menu;
ShipOffer ship_offers[3];
uint16_t fleet_button_was_up;
int16_t ships_ordered[3];
uint16_t amphitheatre_built;
int16_t last_show_turn;
int16_t last_race_turn;
Menu province_games_menu;
Menu rome_games_menu;
uint8_t province_games_prices[4];
char *games_too_dear_text;
char *games_held_text;
Legion legions[13];
Commander commanders[24];
uint16_t legion_infantry_full[3];
uint16_t legion_cavalry_full[3];
Point map_places[37];
Rect force_list_area;
char *force_status_names[3];
Menu force_menu;
uint16_t force_list_shown;
Menu legion_menu;
Menu legion_type_menu;
char *province_short_names[27];
char *legion_type_names[3];
char legion_list_text[18];
char legion_too_dear_text[52];
uint8_t legion_prices[3];
uint8_t *map_rows[200];
uint8_t palace_guard_x[28];
Rect end_turn_button;
Rect year_box;
Point province_fill_places[27];
uint8_t invasion_chance[5][7];
uint8_t random_invasion_chance[6];
uint8_t great_nation_area[7];
uint8_t great_nation_province[7];
uint8_t sea_zone_distance[10];
char *invasion_words[11];
uint16_t foreign_fleet_type[3];
uint16_t foreign_fleet_size[3];
uint8_t great_invasion_chance;
char *continue_text;
MenuItem yes_no_items[2];
Menu yes_no_menu;
char story_quote[2];
Rect story_rest;
uint8_t sound_on;
uint8_t sound_driver_number;
uint16_t sound_present;
uint8_t sound_playing;
SoundFile sound_files[21];
char *answer_kind_names[17];
uint8_t answer_kind_keys[17];
MenuItem talk_items[3];
Menu talk_menu;
uint8_t talk_rank_needed[27];
uint8_t talk_reputation_needed[27];
uint8_t talk_tribute_limit[27];
uint8_t answer_kinds[62];
uint8_t answer_columns[62];
uint8_t *talk_answers[27];
uint8_t talk_reaction_columns[27];
uint8_t *talk_reactions[27];
char *answer_texts[61];
char *rebel_words[4];
char talk_file[10];
char leader_file[12];
char roman_too_large[6];
char *roman_ones[10];
char *roman_tens[10];
char *roman_hundreds[10];
uint16_t screen_page;
uint8_t map_links[37][8];
char *area_names[37];
Province provinces[27];
Point battle_place;
uint8_t province_list_order[27];
char *mood_names[4];
Menu province_menu;
ColumnHeading province_list_headings[4];
char *province_status_names[5];
char *hidden_village_text;
uint8_t landscape_horizon[27];
uint8_t clear_sky_chance[27];
char land_file[11];
char horizon_file[11];
char sky_file[10];
int16_t prestige;
int16_t rank_prestige[8];
uint8_t rank_legions[9];
uint8_t rank_fleets[9];
uint8_t rank;
char *rank_names[9];
Menu rome_menu;
char save_signature[4];
char save_name[6];
char choose_slot_text[23];
char game_description_text[25];
char choose_game_text[22];
Menu save_menu;
Rect save_list_area;
char *save_disk_text;
char *program_disk_text;
char disk_name[3];
char *leader_names[27];
char *wealth_names[4];
char *army_size_names[4];
char *army_courage_names[4];
uint8_t usual_tribute;
Menu tribute_menu;
Menu tribute_policy_menu;
uint8_t picture_palettes[33][16];
char *display_option_names[5];
uint16_t display_option_kinds[5];
char *sound_option_names[8];
uint8_t sound_option_drivers[8];
uint16_t view_color;
uint16_t menu_color;
uint16_t text_erase_color;
uint16_t treasury;
uint16_t turn_number;
uint8_t reputation;
Sprite **sprite_places[14];
char panel_file_name[6];
char *locked_archive_names[7];
char *place_detail_names[7];
char *place_kind_names[4];
char archive_key[6];
uint8_t locked_name_lengths[7];
char *title_lines[9];
Credit credits[19];
WaterColor title_water_colors[5];
uint16_t title_water_screen_colors[5];
uint32_t title_water_moved_at;
uint8_t title_water_step;
uint8_t unit_front[4];
uint8_t unit_depth[4];
uint8_t attack_resistance[3][3][4];
uint8_t attack_strength_per_throw[3];
uint8_t charge_limits[17];
uint16_t battle_first_picture[84];
uint8_t battle_animation_steps[84];
uint8_t unit_animations[5][4][4];
uint8_t *battle_frames[84];
FrameOffset *battle_frame_offsets[84];
uint8_t unit_first_animation[4][2];
uint8_t battle_action_after[5];
uint8_t enemy_colors[16];
uint8_t uniform_colors[27];
BattlePictures battle_pictures[7];
Menu formation_menu;
Menu battle_plan_menu;
uint8_t elephant_rows[5][6];
uint8_t elephant_columns[5];
uint16_t enemy_unit_count;
uint16_t roman_unit_count;
uint16_t cohort_minimum[4];
int8_t turn_rows[4][4];
int8_t turn_columns[4][4];
char *courage_names[4];
Rect battle_buttons[4];
char *battle_button_names[7];
char *cohort_name;
BattleCell near_steps[12];
char *unit_kind_names[4];
uint16_t courage_colors[4];
uint8_t *battle_plan_orders;
Formation *formations[5];
BattlePlan battle_plans[5][5];
uint8_t formation_chances[6][4][5];
uint8_t *enemy_plan_chances[6][5];
char *battle_report_words[25];
Point arena_corner;
char *fighter_files_right[2];
char *fighter_files_left[5];
HallStripe hall_stripes[16];
HallPart hall_parts[14];
char *training_names[4];
char *hunger_names[4];
char *training_price;
MenuItem training_items[4];
Menu training_menu;
Gladiator gladiators[13];
Rect thumb_up_area;
Rect thumb_down_area;
uint8_t defeated_step_right[2];
uint8_t defeated_step_left[5];
MovementStep *movements_right[2];
MovementStep *movements_left[5];
uint8_t careful_moves[10];
uint8_t mixed_moves[10];
uint8_t crowd_sounds[3];
uint8_t arena_reaction;
SpriteNode chariot_parts[48];
uint16_t chariot_part_visible[12];
uint8_t *chariot_part_sprites[4];
uint8_t chariot_first_sprite[4];
uint8_t wreck_first_sprite[4];
SpriteNode *chariot_nodes[4];
Rect track_area;
Rect whole_screen;
FrameOffset *wreck_offsets[3];
uint16_t track_scroll;
Point ceremony_ground;
int8_t ceremony_wave_times[5];
int16_t ceremony_flame_step;
uint16_t driver_box_colors[4];
uint8_t chariot_full_stamina[3];
uint8_t ram_chance[3];
uint8_t race_odds[3];
uint8_t chariot_prices[3];
uint8_t driver_box_sprite[3];
uint8_t chariot_full_wheels[3];
char *chariot_type_names[3];
char *driver_temper_names[3];
char *race_too_dear_text;
char *race_place_texts[4];
char *race_leave_text;
char *race_not_finished_text;
char *driver_color_names[3];
char *driver_bribed_text;
char *physician_text;
char *gods_text;
char *only_once_text;
Menu chariot_menu;
Menu race_menu;
Menu bet_menu;
Menu cheat_menu;
int16_t drivers_turn;
int8_t rival_level_changes[4];
Point track_corners[72];
Point driver_box_places[4];
Point steering_mouse;
uint8_t player_steering;
uint8_t curve_loss[20];
Rect contact_areas[6];
Rect chariot_body;
Rect chariot_wheels;
uint8_t medics_drop_pictures[28];
uint8_t medics_carry_pictures[26];
FrameOffset medics_drop_offsets[28];
FrameOffset medics_carry_offsets[26];
char rival_level;
uint8_t held_action[4];
uint8_t held_action_time[4];
uint16_t mark_lowest_rows[16];
char *epilogue_text;
uint8_t ship_capacity[3];
uint8_t ship_start_condition[3];
int8_t enemy_courage_bonus[4];
int8_t roman_courage_bonus[4];
char *report_words[8];
int8_t steer_towards[16];
int8_t course_weight_x[16];
int8_t course_weight_y[16];
int8_t course_side[16];
int8_t oar_first_frame[16];
int8_t ship_move_step[7];
uint8_t ship_move_delay[7];
uint8_t ship_boards[2];
uint8_t ramp_direction[2][16];
RampPlaces ramp_places[2];
int8_t ramp_end_x[8];
int8_t ramp_end_y[8];
char *boarding_words[8];
uint8_t speed_sounds[5];
void **shape_places[5];
uint8_t shape_sizes[5];
Point ship_start[2];
char *ship_type_names[3];
uint8_t ship_type_keys[3];
MenuItem flagship_items[3];
Menu flagship_menu;
uint16_t water_screen_colors[11];
WaterColor water_colors[11];
char *ship_files[3];
uint32_t water_moved_at;
uint8_t water_steps[2];
uint8_t ship_speeds[3][5];
uint8_t ship_turn_delay[3];
uint8_t ship_speed_delay[3];
char *ship_speed_names[5];
int16_t heading_steps_x[16];
int16_t heading_steps_y[16];
int8_t long_shot_frame[2];
uint8_t long_shot_damage[2][4];
uint8_t close_shot_chance[2][4];
int8_t long_shot_lead[16];
int8_t fire_frame[2];
uint8_t heading_circles[16];
uint8_t type_circles[3];
int8_t close_shot_circle_x[16];
int8_t close_shot_circle_y[16];
uint8_t close_shot_circle_radius[16];
uint8_t escape_flags[2];
int8_t outwards_after[2];
int8_t outwards_before[2];
Rect ship_hull[3];
int16_t sinking_picture_count[3];
char *sinking_file;
uint8_t sinking_file_letters[3];
Sprite *shark_sprites;
int8_t back_off_x[16];
int8_t back_off_y[16];
uint8_t ship_hit_chance[4][3];
uint8_t sunk_ship_hit_chance[4][3];
uint8_t flagship_throws[4];
char *display_problem_names[7];
uint8_t graphics_by_display[5];
uint16_t display_kind;
uint16_t display_problem;
DrawTarget visible_screen;
uint16_t ega_backgrounds_start;
uint8_t tandy_more_pages;
uint16_t draw_color;
uint16_t graphics_display;
Sprite letter_sprite;
Font font;
uint16_t text_color;
uint8_t right_masks[8];
uint8_t left_masks[8];
uint8_t sprite_mask_color;
uint8_t sprite_mask[256];
Font normal_font;
Font small_font;
char fight_level_title[40];
uint8_t cursor_stack[30];
Surface cursor_background;
Point *fill_places;
uint8_t zone_fleets_ready;
uint8_t zone_fleets[3];
uint8_t roman_fleet_total;
uint8_t province_legions[12];
uint8_t legion_total;
uint8_t province_legions_ready;
SoundSlot sound_slots[4];
char save_slot_descriptions[9][49];
char save_file_names[9][13];
char save_description[49];
char save_found_signature[4];
uint8_t battle_terrain;
uint16_t battle_draw_count;
BattleDraw battle_draw_list[36];
uint16_t battle_draw_order[36];
uint16_t battle_next_unit;
uint8_t battle_quiet_rounds;
uint8_t battle_still_rounds[2];
uint8_t opponent_gladiator;
uint8_t player_gladiator;
Fighter right_fighter;
int16_t blows_landed;
int16_t crowd_cheers;
int16_t crowd_mood;
int16_t blows_parried;
int16_t crowd_noise;
int16_t crowd_boos;
Fighter left_fighter;
uint16_t chariot_in_view;
TrackMark track_marks[10];
uint16_t others_in_view;
uint16_t physician_hired;
int16_t gods_invoked;
uint8_t drivers_bribed;
uint16_t talents_after_bet;
uint8_t driver_speed[4];
uint8_t driver_skill[4];
uint8_t shark_frame[2];
int16_t shark_x[2];
int16_t shark_y[2];
uint16_t screen_rows[200];
char file_buffer[5120];
char roman_text[13];
uint8_t last_key;
uint8_t chosen_area;
CampaignTotals campaign_totals;
Surface backgrounds[5];
uint8_t *background_memory;
uint16_t *plane_sizes;
uint16_t plane_block_size;
int16_t sprite_count;
DrawTarget draw_target;
Sprite *pointer_sprite;
uint8_t start_drive;
Sprite *ship_type_sprites[3];
Sprite *fleet_more_sprite;
Sprite *fleet_less_sprite;
Sprite *roman_fleet_sprite;
Sprite *fleet_target_sprite;
Sprite *foreign_fleet_sprite;
Sprite *panel_frame;
CampaignCounts campaign_counts;
Sprite *legion_sprite;
Sprite *legion_at_sea_sprite;
Sprite *legion_target_sprite;
Sprite *palace_sprites;
Sprite *invader_sprite;
Invader invaders[14];
Sprite *menu_button_sprite;
int16_t story_y;
DrawTarget hidden_screen;
Sprite *queen_sprites;
Sprite *talk_window_sprites;
Sprite *mood_sprites;
uint8_t battle_commander;
uint16_t battle_fears_elephants[2];
BattleUnit *battle_units;
uint16_t battle_unit_count;
uint16_t *battle_strength_left;
uint8_t battle_commander_unit;
EnemyArmy enemy_army;
uint8_t battle_start_sound;
uint8_t battle_sound;
uint8_t enemy_formation;
uint8_t roman_formation;
uint8_t enemy_plan;
uint8_t roman_plan;
uint8_t enemy_charges_later;
uint8_t *battle_map;
uint16_t battle_side_moved[2];
Sprite *arena_sprites;
Sprite *fighter_sprites[2];
Sprite *gladiator_sprites;
Sprite *chariot_sprites;
Chariot chariots[4];
Sprite *lap_sprites;
Point *track_map;
TrackPosition track_positions[4];
uint16_t finish_times[4];
uint16_t race_clock;
uint16_t stamina_changed_at[4];
uint16_t race_over;
uint16_t player_speed_changed;
uint16_t player_stamina_changed;
uint16_t laps_changed;
Point chariot_positions[4];
uint8_t chariot_contacts[6][2];
char laps_driven;
Sprite *medic_sprites;
Sprite *ceremony_sprites;
Sprite ceremony_picture;
int16_t ceremony_loaded;
int16_t race_bet;
uint8_t driver_temper[4];
uint16_t player_wheels_changed;
int8_t ship_courage[2];
int8_t ship_bearing[2];
Point ship_positions[2];
uint8_t ship_type[2];
uint8_t speed_name_time;
uint16_t roman_hit_remainder[3];
uint16_t ship_men[2];
uint16_t ship_distance;
uint16_t ramming_ship;
uint16_t losses_delay;
int8_t ship_heading[2];
int8_t ship_speed[2];
int8_t ship_speed_setting[2];
int8_t ship_condition[2];
int8_t ship_oar_frame[2];
int8_t long_shot_state[2];
int8_t speed_input[2];
int8_t steering_input[2];
Point ship_fraction[2];
uint8_t ship_burning[2];
Sprite *ship_sprites[2];
Sprite *oar_sprites[2];
uint8_t ramp_time[2];
Sprite *smoke_sprites;
Sprite *missile_sprites;
int8_t *ship_circle_x;
int8_t *ship_circle_y;
int8_t *ship_circle_radius;
int8_t *ship_bow_x;
int8_t *ship_bow_y;
Sprite *flag_sprites;
int8_t close_shot_state[2];
int16_t close_shot_steps[2];
int16_t long_shot_steps[2];
int8_t missile_heading[4];
Point missile_positions[4];
Point missile_fraction[4];
Rect ship_bounds[2];
uint16_t hits_on_enemy;
uint16_t hits_on_romans;
uint16_t roman_ship_total;
uint16_t enemy_ship_total;
uint16_t roman_men_total;
uint16_t enemy_men_total;

/* Where the starting values are; see data_load. */
const struct place places[] = {
    { &timer_ticks, sizeof timer_ticks, 0x0042, 1, "w" },
    { timer_started_at, sizeof timer_started_at / 16, 0x0046, 16, "w" },
    { &driver_sound_on, sizeof driver_sound_on, 0x008B, 1, "b" },
    { &arrows_held, sizeof arrows_held, 0x00A2, 1, "b" },
    { &arrow_last, sizeof arrow_last, 0x00A3, 1, "b" },
    { &shift_keys, sizeof shift_keys, 0x00A4, 1, "b" },
    { &arrow_repeats, sizeof arrow_repeats, 0x00A5, 1, "b" },
    { arrow_bits, sizeof arrow_bits / 11, 0x00A6, 11, "b" },
    { &mouse_button, sizeof mouse_button, 0x00B2, 1, "h" },
    { &mouse_click_count, sizeof mouse_click_count, 0x00B4, 1, "h" },
    { &mouse_position, sizeof mouse_position / 2, 0x00B6, 2, "h" },
    { &mouse_present, sizeof mouse_present, 0x00BA, 1, "h" },
    { &mouse_limits, sizeof mouse_limits / 4, 0x00BC, 4, "h" },
    { random_state, sizeof random_state / 2, 0x00C8, 2, "h" },
    { rebellion_words, sizeof rebellion_words / 6, 0x01B4, 6, "p" },
    { rebels_words, sizeof rebels_words / 3, 0x01C0, 3, "p" },
    { revolt_words, sizeof revolt_words / 3, 0x01C6, 3, "p" },
    { no_data_memory_text, sizeof no_data_memory_text / 16, 0x0220, 16, "b" },
    { no_dos_memory_text, sizeof no_dos_memory_text / 15, 0x0230, 15, "b" },
    { background_files, sizeof background_files / 5, 0x0250, 5, "tbbhp" },
    { &archive_signature, sizeof archive_signature, 0x0294, 1, "w" },
    { disk_names, sizeof disk_names / 3, 0x0298, 3, "p" },
    { archive_names, sizeof archive_names / 10, 0x029E, 10, "p" },
    { archive_disks, sizeof archive_disks / 20, 0x02B2, 20, "b" },
    { difficulty_names, sizeof difficulty_names / 5, 0x0484, 5, "p" },
    { difficulty, sizeof difficulty / 4, 0x048E, 4, "b" },
    { &game_menu, sizeof game_menu, 0x05A6, 1, "hhhhhmpbbh" },
    { &difficulty_menu, sizeof difficulty_menu, 0x05B8, 1, "hhhhhmpbbh" },
    { &fight_menu, sizeof fight_menu, 0x05CA, 1, "hhhhhmpbbh" },
    { &fight_level_menu, sizeof fight_level_menu, 0x05DC, 1, "hhhhhmpbbh" },
    { &cursor_position, sizeof cursor_position / 2, 0x0680, 2, "h" },
    { &cursor_shape, sizeof cursor_shape, 0x0684, 1, "p" },
    { &cursor_visible, sizeof cursor_visible, 0x0686, 1, "h" },
    { &cursor_stack_count, sizeof cursor_stack_count, 0x068A, 1, "b" },
    { &two_floppy_drives, sizeof two_floppy_drives, 0x0696, 1, "h" },
    { &runs_from_floppy, sizeof runs_from_floppy, 0x0698, 1, "h" },
    { &program_file_name, sizeof program_file_name, 0x06AA, 1, "p" },
    { games_chance, sizeof games_chance / 2, 0x0ED4, 2, "b" },
    { &games_province, sizeof games_province, 0x0ED6, 1, "b" },
    { games_wanted, sizeof games_wanted / 2, 0x0ED8, 2, "h" },
    { event_happened, sizeof event_happened / 19, 0x0EDC, 19, "h" },
    { event_effects, sizeof event_effects / 57, 0x0F02, 57, "b" },
    { event_words, sizeof event_words / 6, 0x0F3C, 6, "p" },
    { event_texts, sizeof event_texts / 19, 0x0F48, 19, "p" },
    { fleet_names, sizeof fleet_names / 7, 0x1100, 7, "p" },
    { fleets, sizeof fleets / 7, 0x110E, 7, "hhhbbbbbb" },
    { ship_type_items, sizeof ship_type_items / 4, 0x116A, 4, "pbbhhhh" },
    { fleet_items, sizeof fleet_items / 4, 0x119A, 4, "pbbhhhh" },
    { &fleet_menu, sizeof fleet_menu, 0x11CA, 1, "hhhhhmpbbh" },
    { &ship_type_menu, sizeof ship_type_menu, 0x11DC, 1, "hhhhhmpbbh" },
    { ship_offers, sizeof ship_offers / 42, 0x11EE, 42, "b" },
    { &fleet_button_was_up, sizeof fleet_button_was_up, 0x12D2, 1, "h" },
    { ships_ordered, sizeof ships_ordered / 3, 0x12D4, 3, "h" },
    { &amphitheatre_built, sizeof amphitheatre_built, 0x154A, 1, "h" },
    { &last_show_turn, sizeof last_show_turn, 0x154C, 1, "h" },
    { &last_race_turn, sizeof last_race_turn, 0x154E, 1, "h" },
    { &province_games_menu, sizeof province_games_menu, 0x15B0, 1, "hhhhhmpbbh" },
    { &rome_games_menu, sizeof rome_games_menu, 0x15C2, 1, "hhhhhmpbbh" },
    { province_games_prices, sizeof province_games_prices / 4, 0x15D4, 4, "b" },
    { &games_too_dear_text, sizeof games_too_dear_text, 0x15D8, 1, "p" },
    { &games_held_text, sizeof games_held_text, 0x15DA, 1, "p" },
    { legions, sizeof legions / 13, 0x1918, 13, "bbbbbbhhbbbbbbbbbb" },
    { commanders, sizeof commanders / 24, 0x1A1C, 24, "hbbbb" },
    { legion_infantry_full, sizeof legion_infantry_full / 3, 0x1AAC, 3, "h" },
    { legion_cavalry_full, sizeof legion_cavalry_full / 3, 0x1AB2, 3, "h" },
    { map_places, sizeof map_places / 74, 0x1AB8, 74, "h" },
    { &force_list_area, sizeof force_list_area / 4, 0x1B4C, 4, "h" },
    { force_status_names, sizeof force_status_names / 3, 0x1B54, 3, "p" },
    { &force_menu, sizeof force_menu, 0x1B7E, 1, "hhhhhmpbbh" },
    { &force_list_shown, sizeof force_list_shown, 0x1B90, 1, "h" },
    { &legion_menu, sizeof legion_menu, 0x1C0A, 1, "hhhhhmpbbh" },
    { &legion_type_menu, sizeof legion_type_menu, 0x1C1C, 1, "hhhhhmpbbh" },
    { province_short_names, sizeof province_short_names / 27, 0x1C2E, 27, "p" },
    { legion_type_names, sizeof legion_type_names / 3, 0x1C64, 3, "p" },
    { legion_list_text, sizeof legion_list_text / 18, 0x1D58, 18, "b" },
    { legion_too_dear_text, sizeof legion_too_dear_text / 52, 0x1D6A, 52, "b" },
    { legion_prices, sizeof legion_prices / 3, 0x1EC8, 3, "b" },
    { map_rows, sizeof map_rows / 200, 0x3A96, 200, "p" },
    { palace_guard_x, sizeof palace_guard_x / 28, 0x3C26, 28, "b" },
    { &end_turn_button, sizeof end_turn_button / 4, 0x3C42, 4, "h" },
    { &year_box, sizeof year_box / 4, 0x3C4A, 4, "h" },
    { province_fill_places, sizeof province_fill_places / 54, 0x3C52, 54, "h" },
    { invasion_chance, sizeof invasion_chance / 35, 0x3D2E, 35, "b" },
    { random_invasion_chance, sizeof random_invasion_chance / 6, 0x3D52, 6, "b" },
    { great_nation_area, sizeof great_nation_area / 7, 0x3D58, 7, "b" },
    { great_nation_province, sizeof great_nation_province / 7, 0x3D60, 7, "b" },
    { sea_zone_distance, sizeof sea_zone_distance / 10, 0x3D70, 10, "b" },
    { invasion_words, sizeof invasion_words / 11, 0x3D7A, 11, "p" },
    { foreign_fleet_type, sizeof foreign_fleet_type / 3, 0x3D90, 3, "h" },
    { foreign_fleet_size, sizeof foreign_fleet_size / 3, 0x3D96, 3, "h" },
    { &great_invasion_chance, sizeof great_invasion_chance, 0x3D9C, 1, "b" },
    { &continue_text, sizeof continue_text, 0x3E40, 1, "p" },
    { yes_no_items, sizeof yes_no_items / 2, 0x3E42, 2, "pbbhhhh" },
    { &yes_no_menu, sizeof yes_no_menu, 0x3E5A, 1, "hhhhhmpbbh" },
    { story_quote, sizeof story_quote / 2, 0x3E72, 2, "b" },
    { &story_rest, sizeof story_rest / 4, 0x3E74, 4, "h" },
    { &sound_on, sizeof sound_on, 0x3EE9, 1, "b" },
    { &sound_driver_number, sizeof sound_driver_number, 0x3EEA, 1, "b" },
    { &sound_present, sizeof sound_present, 0x3EEC, 1, "h" },
    { &sound_playing, sizeof sound_playing, 0x3EEE, 1, "b" },
    { sound_files, sizeof sound_files / 21, 0x3EF0, 21, "th" },
    { answer_kind_names, sizeof answer_kind_names / 17, 0x4028, 17, "p" },
    { answer_kind_keys, sizeof answer_kind_keys / 17, 0x404A, 17, "b" },
    { talk_items, sizeof talk_items / 3, 0x405C, 3, "pbbhhhh" },
    { &talk_menu, sizeof talk_menu, 0x4080, 1, "hhhhhmpbbh" },
    { talk_rank_needed, sizeof talk_rank_needed / 27, 0x4092, 27, "b" },
    { talk_reputation_needed, sizeof talk_reputation_needed / 27, 0x40AE, 27, "b" },
    { talk_tribute_limit, sizeof talk_tribute_limit / 27, 0x40CA, 27, "b" },
    { answer_kinds, sizeof answer_kinds / 62, 0x40E6, 62, "b" },
    { answer_columns, sizeof answer_columns / 62, 0x4124, 62, "b" },
    { talk_answers, sizeof talk_answers / 27, 0x42EC, 27, "p" },
    { talk_reaction_columns, sizeof talk_reaction_columns / 27, 0x4322, 27, "b" },
    { talk_reactions, sizeof talk_reactions / 27, 0x455A, 27, "p" },
    { answer_texts, sizeof answer_texts / 61, 0x4C92, 61, "p" },
    { rebel_words, sizeof rebel_words / 4, 0x4ECC, 4, "p" },
    { talk_file, sizeof talk_file / 10, 0x4EE4, 10, "b" },
    { leader_file, sizeof leader_file / 12, 0x4EEE, 12, "b" },
    { roman_too_large, sizeof roman_too_large / 6, 0x4F54, 6, "b" },
    { roman_ones, sizeof roman_ones / 10, 0x4F5A, 10, "p" },
    { roman_tens, sizeof roman_tens / 10, 0x4F6E, 10, "p" },
    { roman_hundreds, sizeof roman_hundreds / 10, 0x4F82, 10, "p" },
    { &screen_page, sizeof screen_page, 0x4F96, 1, "h" },
    { map_links, sizeof map_links / 296, 0x50EC, 296, "b" },
    { area_names, sizeof area_names / 37, 0x5222, 37, "p" },
    { provinces, sizeof provinces / 27, 0x526C, 27, "hhhhhhbbbbbbbbbbbbbbbbbbbb" },
    { &battle_place, sizeof battle_place / 2, 0x56FE, 2, "h" },
    { province_list_order, sizeof province_list_order / 27, 0x5718, 27, "b" },
    { mood_names, sizeof mood_names / 4, 0x5734, 4, "p" },
    { &province_menu, sizeof province_menu, 0x5790, 1, "hhhhhmpbbh" },
    { province_list_headings, sizeof province_list_headings / 4, 0x57A2, 4, "ph" },
    { province_status_names, sizeof province_status_names / 5, 0x57B2, 5, "t" },
    { &hidden_village_text, sizeof hidden_village_text, 0x57BC, 1, "p" },
    { landscape_horizon, sizeof landscape_horizon / 27, 0x588A, 27, "b" },
    { clear_sky_chance, sizeof clear_sky_chance / 27, 0x58A6, 27, "b" },
    { land_file, sizeof land_file / 11, 0x58C2, 11, "b" },
    { horizon_file, sizeof horizon_file / 11, 0x58CE, 11, "b" },
    { sky_file, sizeof sky_file / 10, 0x58DA, 10, "b" },
    { &prestige, sizeof prestige, 0x594A, 1, "h" },
    { rank_prestige, sizeof rank_prestige / 8, 0x594E, 8, "h" },
    { rank_legions, sizeof rank_legions / 9, 0x595E, 9, "b" },
    { rank_fleets, sizeof rank_fleets / 9, 0x5968, 9, "b" },
    { &rank, sizeof rank, 0x5971, 1, "b" },
    { rank_names, sizeof rank_names / 9, 0x5972, 9, "p" },
    { &rome_menu, sizeof rome_menu, 0x5A30, 1, "hhhhhmpbbh" },
    { save_signature, sizeof save_signature / 4, 0x5B0E, 4, "b" },
    { save_name, sizeof save_name / 6, 0x5B12, 6, "b" },
    { choose_slot_text, sizeof choose_slot_text / 23, 0x5B18, 23, "b" },
    { game_description_text, sizeof game_description_text / 25, 0x5B30, 25, "b" },
    { choose_game_text, sizeof choose_game_text / 22, 0x5B4A, 22, "b" },
    { &save_menu, sizeof save_menu, 0x5BCC, 1, "hhhhhmpbbh" },
    { &save_list_area, sizeof save_list_area / 4, 0x5C42, 4, "h" },
    { &save_disk_text, sizeof save_disk_text, 0x5C4A, 1, "p" },
    { &program_disk_text, sizeof program_disk_text, 0x5C4C, 1, "p" },
    { disk_name, sizeof disk_name / 3, 0x5C4E, 3, "b" },
    { leader_names, sizeof leader_names / 27, 0x5F1C, 27, "p" },
    { wealth_names, sizeof wealth_names / 4, 0x5F52, 4, "t" },
    { army_size_names, sizeof army_size_names / 4, 0x5F5A, 4, "t" },
    { army_courage_names, sizeof army_courage_names / 4, 0x5F62, 4, "p" },
    { &usual_tribute, sizeof usual_tribute, 0x5FC0, 1, "b" },
    { &tribute_menu, sizeof tribute_menu, 0x6054, 1, "hhhhhmpbbh" },
    { &tribute_policy_menu, sizeof tribute_policy_menu, 0x60AE, 1, "hhhhhmpbbh" },
    { picture_palettes, sizeof picture_palettes / 528, 0x60C0, 528, "b" },
    { display_option_names, sizeof display_option_names / 5, 0x6304, 5, "p" },
    { display_option_kinds, sizeof display_option_kinds / 5, 0x630E, 5, "h" },
    { sound_option_names, sizeof sound_option_names / 8, 0x6318, 8, "p" },
    { sound_option_drivers, sizeof sound_option_drivers / 8, 0x6328, 8, "b" },
    { &view_color, sizeof view_color, 0x6344, 1, "h" },
    { &menu_color, sizeof menu_color, 0x6346, 1, "h" },
    { &text_erase_color, sizeof text_erase_color, 0x6348, 1, "h" },
    { &treasury, sizeof treasury, 0x634A, 1, "h" },
    { &turn_number, sizeof turn_number, 0x634C, 1, "h" },
    { &reputation, sizeof reputation, 0x634E, 1, "b" },
    { sprite_places, sizeof sprite_places / 14, 0x6350, 14, "p" },
    { panel_file_name, sizeof panel_file_name / 6, 0x636C, 6, "b" },
    { locked_archive_names, sizeof locked_archive_names / 7, 0x6420, 7, "p" },
    { place_detail_names, sizeof place_detail_names / 7, 0x642E, 7, "p" },
    { place_kind_names, sizeof place_kind_names / 4, 0x643C, 4, "p" },
    { archive_key, sizeof archive_key / 6, 0x6444, 6, "b" },
    { locked_name_lengths, sizeof locked_name_lengths / 7, 0x644A, 7, "b" },
    { title_lines, sizeof title_lines / 9, 0x6A5C, 9, "p" },
    { credits, sizeof credits / 19, 0x6A6E, 19, "tt" },
    { title_water_colors, sizeof title_water_colors / 15, 0x6ABA, 15, "h" },
    { title_water_screen_colors, sizeof title_water_screen_colors / 5, 0x6AD8, 5, "h" },
    { &title_water_moved_at, sizeof title_water_moved_at, 0x6AE2, 1, "w" },
    { &title_water_step, sizeof title_water_step, 0x6AE6, 1, "b" },
    { unit_front, sizeof unit_front / 4, 0x6AE8, 4, "b" },
    { unit_depth, sizeof unit_depth / 4, 0x6AEC, 4, "b" },
    { attack_resistance, sizeof attack_resistance / 36, 0x6AF0, 36, "b" },
    { attack_strength_per_throw, sizeof attack_strength_per_throw / 3, 0x6B14, 3, "b" },
    { charge_limits, sizeof charge_limits / 17, 0x6B18, 17, "b" },
    { battle_first_picture, sizeof battle_first_picture / 84, 0x6B28, 84, "h" },
    { battle_animation_steps, sizeof battle_animation_steps / 84, 0x6BD0, 84, "b" },
    { unit_animations, sizeof unit_animations / 80, 0x6C24, 80, "b" },
    { battle_frames, sizeof battle_frames / 84, 0x6DA6, 84, "p" },
    { battle_frame_offsets, sizeof battle_frame_offsets / 84, 0x719C, 84, "p" },
    { unit_first_animation, sizeof unit_first_animation / 8, 0x7244, 8, "b" },
    { battle_action_after, sizeof battle_action_after / 5, 0x724C, 5, "b" },
    { enemy_colors, sizeof enemy_colors / 16, 0x7252, 16, "b" },
    { uniform_colors, sizeof uniform_colors / 27, 0x7262, 27, "b" },
    { battle_pictures, sizeof battle_pictures / 7, 0x727E, 7, "hpbbbbp" },
    { &formation_menu, sizeof formation_menu, 0x73B6, 1, "hhhhhmpbbh" },
    { &battle_plan_menu, sizeof battle_plan_menu, 0x73C8, 1, "hhhhhmpbbh" },
    { elephant_rows, sizeof elephant_rows / 30, 0x73DA, 30, "b" },
    { elephant_columns, sizeof elephant_columns / 5, 0x73F8, 5, "b" },
    { &enemy_unit_count, sizeof enemy_unit_count, 0x73FE, 1, "h" },
    { &roman_unit_count, sizeof roman_unit_count, 0x7400, 1, "h" },
    { cohort_minimum, sizeof cohort_minimum / 4, 0x7402, 4, "h" },
    { turn_rows, sizeof turn_rows / 16, 0x740A, 16, "b" },
    { turn_columns, sizeof turn_columns / 16, 0x741A, 16, "b" },
    { courage_names, sizeof courage_names / 4, 0x7486, 4, "p" },
    { battle_buttons, sizeof battle_buttons / 16, 0x748E, 16, "h" },
    { battle_button_names, sizeof battle_button_names / 7, 0x74AE, 7, "p" },
    { &cohort_name, sizeof cohort_name, 0x74BA, 1, "p" },
    { near_steps, sizeof near_steps / 24, 0x74BC, 24, "b" },
    { unit_kind_names, sizeof unit_kind_names / 4, 0x753C, 4, "p" },
    { courage_colors, sizeof courage_colors / 4, 0x7544, 4, "h" },
    { &battle_plan_orders, sizeof battle_plan_orders, 0x76EA, 1, "p" },
    { formations, sizeof formations / 5, 0x76EC, 5, "p" },
    { battle_plans, sizeof battle_plans / 25, 0x76F6, 25, "thhhh" },
    { formation_chances, sizeof formation_chances / 120, 0x77F0, 120, "b" },
    { enemy_plan_chances, sizeof enemy_plan_chances / 30, 0x7986, 30, "p" },
    { battle_report_words, sizeof battle_report_words / 25, 0x7AD4, 25, "p" },
    { &arena_corner, sizeof arena_corner / 2, 0x7BC8, 2, "h" },
    { fighter_files_right, sizeof fighter_files_right / 2, 0x7BCC, 2, "t" },
    { fighter_files_left, sizeof fighter_files_left / 5, 0x7BD0, 5, "t" },
    { hall_stripes, sizeof hall_stripes / 16, 0x7BDA, 16, "hbb" },
    { hall_parts, sizeof hall_parts / 14, 0x7C1A, 14, "hhbb" },
    { training_names, sizeof training_names / 4, 0x7C6E, 4, "p" },
    { hunger_names, sizeof hunger_names / 4, 0x7C76, 4, "p" },
    { &training_price, sizeof training_price, 0x7C7E, 1, "p" },
    { training_items, sizeof training_items / 4, 0x7C80, 4, "pbbhhhh" },
    { &training_menu, sizeof training_menu, 0x7CB0, 1, "hhhhhmpbbh" },
    { gladiators, sizeof gladiators / 13, 0x7E3E, 13, "hbbbbbbbb" },
    { &thumb_up_area, sizeof thumb_up_area / 4, 0x7EC0, 4, "h" },
    { &thumb_down_area, sizeof thumb_down_area / 4, 0x7EC8, 4, "h" },
    { defeated_step_right, sizeof defeated_step_right / 2, 0x7ED0, 2, "b" },
    { defeated_step_left, sizeof defeated_step_left / 5, 0x7ED2, 5, "b" },
    { movements_right, sizeof movements_right / 2, 0x7FE8, 2, "p" },
    { movements_left, sizeof movements_left / 5, 0x7FEC, 5, "p" },
    { careful_moves, sizeof careful_moves / 10, 0x7FF6, 10, "b" },
    { mixed_moves, sizeof mixed_moves / 10, 0x8000, 10, "b" },
    { crowd_sounds, sizeof crowd_sounds / 3, 0x800A, 3, "b" },
    { &arena_reaction, sizeof arena_reaction, 0x800D, 1, "b" },
    { chariot_parts, sizeof chariot_parts / 48, 0x808C, 48, "ppppbbhbbbb" },
    { chariot_part_visible, sizeof chariot_part_visible / 12, 0x83A4, 12, "h" },
    { chariot_part_sprites, sizeof chariot_part_sprites / 4, 0x83BC, 4, "p" },
    { chariot_first_sprite, sizeof chariot_first_sprite / 4, 0x83C4, 4, "b" },
    { wreck_first_sprite, sizeof wreck_first_sprite / 4, 0x83C8, 4, "b" },
    { chariot_nodes, sizeof chariot_nodes / 4, 0x83CC, 4, "p" },
    { &track_area, sizeof track_area / 4, 0x83D4, 4, "h" },
    { &whole_screen, sizeof whole_screen / 4, 0x83DC, 4, "h" },
    { wreck_offsets, sizeof wreck_offsets / 3, 0x83E4, 3, "p" },
    { &track_scroll, sizeof track_scroll, 0x83EA, 1, "h" },
    { &ceremony_ground, sizeof ceremony_ground / 2, 0x840E, 2, "h" },
    { ceremony_wave_times, sizeof ceremony_wave_times / 5, 0x8412, 5, "b" },
    { &ceremony_flame_step, sizeof ceremony_flame_step, 0x8418, 1, "h" },
    { driver_box_colors, sizeof driver_box_colors / 4, 0x87DE, 4, "h" },
    { chariot_full_stamina, sizeof chariot_full_stamina / 3, 0x87E6, 3, "b" },
    { ram_chance, sizeof ram_chance / 3, 0x87EA, 3, "b" },
    { race_odds, sizeof race_odds / 3, 0x87EE, 3, "b" },
    { chariot_prices, sizeof chariot_prices / 3, 0x87F2, 3, "b" },
    { driver_box_sprite, sizeof driver_box_sprite / 3, 0x87F6, 3, "b" },
    { chariot_full_wheels, sizeof chariot_full_wheels / 3, 0x87FA, 3, "b" },
    { chariot_type_names, sizeof chariot_type_names / 3, 0x87FE, 3, "p" },
    { driver_temper_names, sizeof driver_temper_names / 3, 0x8804, 3, "p" },
    { &race_too_dear_text, sizeof race_too_dear_text, 0x880A, 1, "p" },
    { race_place_texts, sizeof race_place_texts / 4, 0x880C, 4, "p" },
    { &race_leave_text, sizeof race_leave_text, 0x8814, 1, "p" },
    { &race_not_finished_text, sizeof race_not_finished_text, 0x8816, 1, "p" },
    { driver_color_names, sizeof driver_color_names / 3, 0x8818, 3, "p" },
    { &driver_bribed_text, sizeof driver_bribed_text, 0x881E, 1, "p" },
    { &physician_text, sizeof physician_text, 0x8820, 1, "p" },
    { &gods_text, sizeof gods_text, 0x8822, 1, "p" },
    { &only_once_text, sizeof only_once_text, 0x8824, 1, "p" },
    { &chariot_menu, sizeof chariot_menu, 0x88E6, 1, "hhhhhmpbbh" },
    { &race_menu, sizeof race_menu, 0x88F8, 1, "hhhhhmpbbh" },
    { &bet_menu, sizeof bet_menu, 0x890A, 1, "hhhhhmpbbh" },
    { &cheat_menu, sizeof cheat_menu, 0x891C, 1, "hhhhhmpbbh" },
    { &drivers_turn, sizeof drivers_turn, 0x892E, 1, "h" },
    { rival_level_changes, sizeof rival_level_changes / 4, 0x8966, 4, "b" },
    { track_corners, sizeof track_corners / 144, 0x896A, 144, "h" },
    { driver_box_places, sizeof driver_box_places / 8, 0x8A8A, 8, "h" },
    { &steering_mouse, sizeof steering_mouse / 2, 0x8A9A, 2, "h" },
    { &player_steering, sizeof player_steering, 0x8A9E, 1, "b" },
    { curve_loss, sizeof curve_loss / 20, 0x8AA0, 20, "b" },
    { contact_areas, sizeof contact_areas / 24, 0x8AB4, 24, "h" },
    { &chariot_body, sizeof chariot_body / 4, 0x8AE4, 4, "h" },
    { &chariot_wheels, sizeof chariot_wheels / 4, 0x8AEC, 4, "h" },
    { medics_drop_pictures, sizeof medics_drop_pictures / 28, 0x8B04, 28, "b" },
    { medics_carry_pictures, sizeof medics_carry_pictures / 26, 0x8B20, 26, "b" },
    { medics_drop_offsets, sizeof medics_drop_offsets / 56, 0x8B3A, 56, "b" },
    { medics_carry_offsets, sizeof medics_carry_offsets / 52, 0x8B72, 52, "b" },
    { &rival_level, sizeof rival_level, 0x8BA6, 1, "b" },
    { held_action, sizeof held_action / 4, 0x8BA8, 4, "b" },
    { held_action_time, sizeof held_action_time / 4, 0x8BAC, 4, "b" },
    { mark_lowest_rows, sizeof mark_lowest_rows / 16, 0x8BB8, 16, "h" },
    { &epilogue_text, sizeof epilogue_text, 0x8CCE, 1, "p" },
    { ship_capacity, sizeof ship_capacity / 3, 0x8EDE, 3, "b" },
    { ship_start_condition, sizeof ship_start_condition / 3, 0x8EE2, 3, "b" },
    { enemy_courage_bonus, sizeof enemy_courage_bonus / 4, 0x8EE6, 4, "b" },
    { roman_courage_bonus, sizeof roman_courage_bonus / 4, 0x8EEA, 4, "b" },
    { report_words, sizeof report_words / 8, 0x9396, 8, "p" },
    { steer_towards, sizeof steer_towards / 16, 0x93A6, 16, "b" },
    { course_weight_x, sizeof course_weight_x / 16, 0x93B6, 16, "b" },
    { course_weight_y, sizeof course_weight_y / 16, 0x93C6, 16, "b" },
    { course_side, sizeof course_side / 16, 0x93D6, 16, "b" },
    { oar_first_frame, sizeof oar_first_frame / 16, 0x93E6, 16, "b" },
    { ship_move_step, sizeof ship_move_step / 7, 0x93F6, 7, "b" },
    { ship_move_delay, sizeof ship_move_delay / 7, 0x93FE, 7, "b" },
    { ship_boards, sizeof ship_boards / 2, 0x95D2, 2, "b" },
    { ramp_direction, sizeof ramp_direction / 32, 0x95D4, 32, "b" },
    { ramp_places, sizeof ramp_places / 192, 0x95F4, 192, "b" },
    { ramp_end_x, sizeof ramp_end_x / 8, 0x96B4, 8, "b" },
    { ramp_end_y, sizeof ramp_end_y / 8, 0x96BC, 8, "b" },
    { boarding_words, sizeof boarding_words / 8, 0x96C4, 8, "p" },
    { speed_sounds, sizeof speed_sounds / 5, 0x9704, 5, "b" },
    { shape_places, sizeof shape_places / 5, 0x970A, 5, "p" },
    { shape_sizes, sizeof shape_sizes / 5, 0x9714, 5, "b" },
    { ship_start, sizeof ship_start / 4, 0x971A, 4, "h" },
    { ship_type_names, sizeof ship_type_names / 3, 0x9722, 3, "p" },
    { ship_type_keys, sizeof ship_type_keys / 3, 0x9728, 3, "b" },
    { flagship_items, sizeof flagship_items / 3, 0x972C, 3, "pbbhhhh" },
    { &flagship_menu, sizeof flagship_menu, 0x9750, 1, "hhhhhmpbbh" },
    { water_screen_colors, sizeof water_screen_colors / 11, 0x9762, 11, "h" },
    { water_colors, sizeof water_colors / 33, 0x9778, 33, "h" },
    { ship_files, sizeof ship_files / 3, 0x980C, 3, "p" },
    { &water_moved_at, sizeof water_moved_at, 0x9812, 1, "w" },
    { water_steps, sizeof water_steps / 2, 0x9816, 2, "b" },
    { ship_speeds, sizeof ship_speeds / 15, 0x9818, 15, "b" },
    { ship_turn_delay, sizeof ship_turn_delay / 3, 0x9828, 3, "b" },
    { ship_speed_delay, sizeof ship_speed_delay / 3, 0x982C, 3, "b" },
    { ship_speed_names, sizeof ship_speed_names / 5, 0x9870, 5, "p" },
    { heading_steps_x, sizeof heading_steps_x / 16, 0x987A, 16, "h" },
    { heading_steps_y, sizeof heading_steps_y / 16, 0x989A, 16, "h" },
    { long_shot_frame, sizeof long_shot_frame / 2, 0x98BE, 2, "b" },
    { long_shot_damage, sizeof long_shot_damage / 8, 0x98C0, 8, "b" },
    { close_shot_chance, sizeof close_shot_chance / 8, 0x98C8, 8, "b" },
    { long_shot_lead, sizeof long_shot_lead / 16, 0x98D0, 16, "b" },
    { fire_frame, sizeof fire_frame / 2, 0x98E0, 2, "b" },
    { heading_circles, sizeof heading_circles / 16, 0x98E2, 16, "b" },
    { type_circles, sizeof type_circles / 3, 0x98F2, 3, "b" },
    { close_shot_circle_x, sizeof close_shot_circle_x / 16, 0x98F6, 16, "b" },
    { close_shot_circle_y, sizeof close_shot_circle_y / 16, 0x9906, 16, "b" },
    { close_shot_circle_radius, sizeof close_shot_circle_radius / 16, 0x9916, 16, "b" },
    { escape_flags, sizeof escape_flags / 2, 0x9926, 2, "b" },
    { outwards_after, sizeof outwards_after / 2, 0x9928, 2, "b" },
    { outwards_before, sizeof outwards_before / 2, 0x992A, 2, "b" },
    { ship_hull, sizeof ship_hull / 12, 0x9932, 12, "h" },
    { sinking_picture_count, sizeof sinking_picture_count / 3, 0x994A, 3, "h" },
    { &sinking_file, sizeof sinking_file, 0x9950, 1, "p" },
    { sinking_file_letters, sizeof sinking_file_letters / 3, 0x9952, 3, "b" },
    { &shark_sprites, sizeof shark_sprites, 0x9956, 1, "p" },
    { back_off_x, sizeof back_off_x / 16, 0x9958, 16, "b" },
    { back_off_y, sizeof back_off_y / 16, 0x9968, 16, "b" },
    { ship_hit_chance, sizeof ship_hit_chance / 12, 0x99BC, 12, "b" },
    { sunk_ship_hit_chance, sizeof sunk_ship_hit_chance / 12, 0x99C8, 12, "b" },
    { flagship_throws, sizeof flagship_throws / 4, 0x99D4, 4, "b" },
    { display_problem_names, sizeof display_problem_names / 7, 0x9A9E, 7, "p" },
    { graphics_by_display, sizeof graphics_by_display / 5, 0x9AAC, 5, "b" },
    { &display_kind, sizeof display_kind, 0x9AB2, 1, "h" },
    { &display_problem, sizeof display_problem, 0x9AB4, 1, "h" },
    { &visible_screen, sizeof visible_screen, 0x9AB6, 1, "pfhhhhhh" },
    { &ega_backgrounds_start, sizeof ega_backgrounds_start, 0x9AD8, 1, "h" },
    { &tandy_more_pages, sizeof tandy_more_pages, 0x9AF8, 1, "b" },
    { &draw_color, sizeof draw_color, 0x9AFA, 1, "h" },
    { &graphics_display, sizeof graphics_display, 0x9B26, 1, "h" },
    { &letter_sprite, sizeof letter_sprite, 0x9B48, 1, "hhhbbbbf" },
    { &font, sizeof font, 0x9B56, 1, "pppbbbb" },
    { &text_color, sizeof text_color, 0x9B69, 1, "h" },
    { right_masks, sizeof right_masks / 8, 0x9B6C, 8, "b" },
    { left_masks, sizeof left_masks / 8, 0x9B74, 8, "b" },
    { &sprite_mask_color, sizeof sprite_mask_color, 0x9B85, 1, "b" },
    { sprite_mask, sizeof sprite_mask / 256, 0x9B86, 256, "b" },
    { &normal_font, sizeof normal_font, 0xA05C, 1, "pppbbbb" },
    { &small_font, sizeof small_font, 0xA3B4, 1, "pppbbbb" },
    { fight_level_title, sizeof fight_level_title / 40, 0xA64C, 40, "b" },
    { cursor_stack, sizeof cursor_stack / 30, 0xA674, 30, "b" },
    { &cursor_background, sizeof cursor_background, 0xA692, 1, "fhh" },
    { &fill_places, sizeof fill_places, 0xA69A, 1, "p" },
    { &zone_fleets_ready, sizeof zone_fleets_ready, 0xA69C, 1, "b" },
    { zone_fleets, sizeof zone_fleets / 3, 0xA69E, 3, "b" },
    { &roman_fleet_total, sizeof roman_fleet_total, 0xA6A1, 1, "b" },
    { province_legions, sizeof province_legions / 12, 0xA6A2, 12, "b" },
    { &legion_total, sizeof legion_total, 0xA6AE, 1, "b" },
    { &province_legions_ready, sizeof province_legions_ready, 0xA6AF, 1, "b" },
    { save_slot_descriptions, sizeof save_slot_descriptions / 441, 0xA6C0, 441, "b" },
    { save_file_names, sizeof save_file_names / 117, 0xA87A, 117, "b" },
    { save_description, sizeof save_description / 49, 0xA8F0, 49, "b" },
    { save_found_signature, sizeof save_found_signature / 4, 0xA922, 4, "b" },
    { &battle_terrain, sizeof battle_terrain, 0xA926, 1, "b" },
    { &battle_draw_count, sizeof battle_draw_count, 0xA928, 1, "h" },
    { battle_draw_list, sizeof battle_draw_list / 36, 0xA92A, 36, "hhbb" },
    { battle_draw_order, sizeof battle_draw_order / 36, 0xAA02, 36, "h" },
    { &battle_next_unit, sizeof battle_next_unit, 0xAA4A, 1, "h" },
    { &battle_quiet_rounds, sizeof battle_quiet_rounds, 0xAA4C, 1, "b" },
    { battle_still_rounds, sizeof battle_still_rounds / 2, 0xAA4E, 2, "b" },
    { &opponent_gladiator, sizeof opponent_gladiator, 0xAA50, 1, "b" },
    { &player_gladiator, sizeof player_gladiator, 0xAA51, 1, "b" },
    { &right_fighter, sizeof right_fighter, 0xAA52, 1, "phhbbbbbb" },
    { &blows_landed, sizeof blows_landed, 0xAA5E, 1, "h" },
    { &crowd_cheers, sizeof crowd_cheers, 0xAA60, 1, "h" },
    { &crowd_mood, sizeof crowd_mood, 0xAA62, 1, "h" },
    { &blows_parried, sizeof blows_parried, 0xAA64, 1, "h" },
    { &crowd_noise, sizeof crowd_noise, 0xAA66, 1, "h" },
    { &crowd_boos, sizeof crowd_boos, 0xAA68, 1, "h" },
    { &left_fighter, sizeof left_fighter, 0xAA6A, 1, "phhbbbbbb" },
    { &chariot_in_view, sizeof chariot_in_view, 0xAA76, 1, "h" },
    { track_marks, sizeof track_marks / 30, 0xAA78, 30, "h" },
    { &others_in_view, sizeof others_in_view, 0xAAB4, 1, "h" },
    { &physician_hired, sizeof physician_hired, 0xAAB6, 1, "h" },
    { &gods_invoked, sizeof gods_invoked, 0xAAB8, 1, "h" },
    { &drivers_bribed, sizeof drivers_bribed, 0xAABA, 1, "b" },
    { &talents_after_bet, sizeof talents_after_bet, 0xAABC, 1, "h" },
    { driver_speed, sizeof driver_speed / 4, 0xAABE, 4, "b" },
    { driver_skill, sizeof driver_skill / 4, 0xAAC2, 4, "b" },
    { shark_frame, sizeof shark_frame / 2, 0xAAC6, 2, "b" },
    { shark_x, sizeof shark_x / 2, 0xAAC8, 2, "h" },
    { shark_y, sizeof shark_y / 2, 0xAACC, 2, "h" },
    { screen_rows, sizeof screen_rows / 200, 0xAAD0, 200, "h" },
    { file_buffer, sizeof file_buffer / 5120, 0xAC60, 5120, "b" },
    { roman_text, sizeof roman_text / 13, 0xC072, 13, "b" },
    { &last_key, sizeof last_key, 0xC07F, 1, "b" },
    { &chosen_area, sizeof chosen_area, 0xC080, 1, "b" },
    { &campaign_totals, sizeof campaign_totals / 7, 0xC082, 7, "w" },
    { backgrounds, sizeof backgrounds / 5, 0xC09E, 5, "fhh" },
    { &plane_sizes, sizeof plane_sizes, 0xC0CA, 1, "p" },
    { &plane_block_size, sizeof plane_block_size, 0xC0CC, 1, "h" },
    { &sprite_count, sizeof sprite_count, 0xC0CE, 1, "h" },
    { &draw_target, sizeof draw_target, 0xC0D0, 1, "pfhhhhhh" },
    { &pointer_sprite, sizeof pointer_sprite, 0xC0E2, 1, "p" },
    { &start_drive, sizeof start_drive, 0xC0E4, 1, "b" },
    { ship_type_sprites, sizeof ship_type_sprites / 3, 0xC0E6, 3, "p" },
    { &fleet_more_sprite, sizeof fleet_more_sprite, 0xC0EC, 1, "p" },
    { &fleet_less_sprite, sizeof fleet_less_sprite, 0xC0EE, 1, "p" },
    { &roman_fleet_sprite, sizeof roman_fleet_sprite, 0xC0F0, 1, "p" },
    { &fleet_target_sprite, sizeof fleet_target_sprite, 0xC0F2, 1, "p" },
    { &foreign_fleet_sprite, sizeof foreign_fleet_sprite, 0xC0F4, 1, "p" },
    { &panel_frame, sizeof panel_frame, 0xC0F6, 1, "p" },
    { &campaign_counts, sizeof campaign_counts / 8, 0xC0F8, 8, "h" },
    { &legion_sprite, sizeof legion_sprite, 0xC108, 1, "p" },
    { &legion_at_sea_sprite, sizeof legion_at_sea_sprite, 0xC10A, 1, "p" },
    { &legion_target_sprite, sizeof legion_target_sprite, 0xC10C, 1, "p" },
    { &palace_sprites, sizeof palace_sprites, 0xC10E, 1, "p" },
    { &invader_sprite, sizeof invader_sprite, 0xC110, 1, "p" },
    { invaders, sizeof invaders / 14, 0xC112, 14, "bbhhhhbbbb" },
    { &menu_button_sprite, sizeof menu_button_sprite, 0xC1D6, 1, "p" },
    { &story_y, sizeof story_y, 0xC1D8, 1, "h" },
    { &hidden_screen, sizeof hidden_screen, 0xC1DA, 1, "pfhhhhhh" },
    { &queen_sprites, sizeof queen_sprites, 0xC1EC, 1, "p" },
    { &talk_window_sprites, sizeof talk_window_sprites, 0xC1EE, 1, "p" },
    { &mood_sprites, sizeof mood_sprites, 0xC28A, 1, "p" },
    { &battle_commander, sizeof battle_commander, 0xC28C, 1, "b" },
    { battle_fears_elephants, sizeof battle_fears_elephants / 2, 0xC28E, 2, "h" },
    { &battle_units, sizeof battle_units, 0xC292, 1, "p" },
    { &battle_unit_count, sizeof battle_unit_count, 0xC294, 1, "h" },
    { &battle_strength_left, sizeof battle_strength_left, 0xC296, 1, "p" },
    { &battle_commander_unit, sizeof battle_commander_unit, 0xC298, 1, "b" },
    { &enemy_army, sizeof enemy_army, 0xC29A, 1, "hhhhbbbb" },
    { &battle_start_sound, sizeof battle_start_sound, 0xC2A6, 1, "b" },
    { &battle_sound, sizeof battle_sound, 0xC2A7, 1, "b" },
    { &enemy_formation, sizeof enemy_formation, 0xC2A9, 1, "b" },
    { &roman_formation, sizeof roman_formation, 0xC2AA, 1, "b" },
    { &enemy_plan, sizeof enemy_plan, 0xC2AB, 1, "b" },
    { &roman_plan, sizeof roman_plan, 0xC2AC, 1, "b" },
    { &enemy_charges_later, sizeof enemy_charges_later, 0xC2AD, 1, "b" },
    { &battle_map, sizeof battle_map, 0xC2AE, 1, "p" },
    { battle_side_moved, sizeof battle_side_moved / 2, 0xC2B0, 2, "h" },
    { &arena_sprites, sizeof arena_sprites, 0xC2B4, 1, "p" },
    { fighter_sprites, sizeof fighter_sprites / 2, 0xC2B6, 2, "p" },
    { &gladiator_sprites, sizeof gladiator_sprites, 0xC2BA, 1, "p" },
    { &chariot_sprites, sizeof chariot_sprites, 0xC2BC, 1, "p" },
    { chariots, sizeof chariots / 4, 0xC2BE, 4, "hhhbbbbbbbbbbbb" },
    { &lap_sprites, sizeof lap_sprites, 0xC306, 1, "p" },
    { &track_map, sizeof track_map, 0xC308, 1, "p" },
    { track_positions, sizeof track_positions / 8, 0xC30A, 8, "h" },
    { finish_times, sizeof finish_times / 4, 0xC31A, 4, "h" },
    { &race_clock, sizeof race_clock, 0xC322, 1, "h" },
    { stamina_changed_at, sizeof stamina_changed_at / 4, 0xC324, 4, "h" },
    { &race_over, sizeof race_over, 0xC32C, 1, "h" },
    { &player_speed_changed, sizeof player_speed_changed, 0xC32E, 1, "h" },
    { &player_stamina_changed, sizeof player_stamina_changed, 0xC330, 1, "h" },
    { &laps_changed, sizeof laps_changed, 0xC332, 1, "h" },
    { chariot_positions, sizeof chariot_positions / 8, 0xC334, 8, "h" },
    { chariot_contacts, sizeof chariot_contacts / 12, 0xC344, 12, "b" },
    { &laps_driven, sizeof laps_driven, 0xC350, 1, "b" },
    { &medic_sprites, sizeof medic_sprites, 0xC352, 1, "p" },
    { &ceremony_sprites, sizeof ceremony_sprites, 0xC354, 1, "p" },
    { &ceremony_picture, sizeof ceremony_picture, 0xC356, 1, "hhhbbbbf" },
    { &ceremony_loaded, sizeof ceremony_loaded, 0xC364, 1, "h" },
    { &race_bet, sizeof race_bet, 0xC366, 1, "h" },
    { driver_temper, sizeof driver_temper / 4, 0xC368, 4, "b" },
    { &player_wheels_changed, sizeof player_wheels_changed, 0xC36C, 1, "h" },
    { ship_courage, sizeof ship_courage / 2, 0xC36E, 2, "b" },
    { ship_bearing, sizeof ship_bearing / 2, 0xC370, 2, "b" },
    { ship_positions, sizeof ship_positions / 4, 0xC372, 4, "h" },
    { ship_type, sizeof ship_type / 2, 0xC37A, 2, "b" },
    { &speed_name_time, sizeof speed_name_time, 0xC37C, 1, "b" },
    { roman_hit_remainder, sizeof roman_hit_remainder / 3, 0xC37E, 3, "h" },
    { ship_men, sizeof ship_men / 2, 0xC384, 2, "h" },
    { &ship_distance, sizeof ship_distance, 0xC388, 1, "h" },
    { &ramming_ship, sizeof ramming_ship, 0xC38A, 1, "h" },
    { &losses_delay, sizeof losses_delay, 0xC38C, 1, "h" },
    { ship_heading, sizeof ship_heading / 2, 0xC38E, 2, "b" },
    { ship_speed, sizeof ship_speed / 2, 0xC390, 2, "b" },
    { ship_speed_setting, sizeof ship_speed_setting / 2, 0xC392, 2, "b" },
    { ship_condition, sizeof ship_condition / 2, 0xC394, 2, "b" },
    { ship_oar_frame, sizeof ship_oar_frame / 2, 0xC396, 2, "b" },
    { long_shot_state, sizeof long_shot_state / 2, 0xC398, 2, "b" },
    { speed_input, sizeof speed_input / 2, 0xC39A, 2, "b" },
    { steering_input, sizeof steering_input / 2, 0xC39C, 2, "b" },
    { ship_fraction, sizeof ship_fraction / 4, 0xC39E, 4, "h" },
    { ship_burning, sizeof ship_burning / 2, 0xC3A6, 2, "b" },
    { ship_sprites, sizeof ship_sprites / 2, 0xC3A8, 2, "p" },
    { oar_sprites, sizeof oar_sprites / 2, 0xC3AC, 2, "p" },
    { ramp_time, sizeof ramp_time / 2, 0xC3B0, 2, "b" },
    { &smoke_sprites, sizeof smoke_sprites, 0xC3B2, 1, "p" },
    { &missile_sprites, sizeof missile_sprites, 0xC3B4, 1, "p" },
    { &ship_circle_x, sizeof ship_circle_x, 0xC3B6, 1, "p" },
    { &ship_circle_y, sizeof ship_circle_y, 0xC3B8, 1, "p" },
    { &ship_circle_radius, sizeof ship_circle_radius, 0xC3BA, 1, "p" },
    { &ship_bow_x, sizeof ship_bow_x, 0xC3BC, 1, "p" },
    { &ship_bow_y, sizeof ship_bow_y, 0xC3BE, 1, "p" },
    { &flag_sprites, sizeof flag_sprites, 0xC3C0, 1, "p" },
    { close_shot_state, sizeof close_shot_state / 2, 0xC3C2, 2, "b" },
    { close_shot_steps, sizeof close_shot_steps / 2, 0xC3C4, 2, "h" },
    { long_shot_steps, sizeof long_shot_steps / 2, 0xC3C8, 2, "h" },
    { missile_heading, sizeof missile_heading / 4, 0xC3CC, 4, "b" },
    { missile_positions, sizeof missile_positions / 8, 0xC3D0, 8, "h" },
    { missile_fraction, sizeof missile_fraction / 8, 0xC3E0, 8, "h" },
    { ship_bounds, sizeof ship_bounds / 8, 0xC3F0, 8, "h" },
    { &hits_on_enemy, sizeof hits_on_enemy, 0xC400, 1, "h" },
    { &hits_on_romans, sizeof hits_on_romans, 0xC402, 1, "h" },
    { &roman_ship_total, sizeof roman_ship_total, 0xC404, 1, "h" },
    { &enemy_ship_total, sizeof enemy_ship_total, 0xC406, 1, "h" },
    { &roman_men_total, sizeof roman_men_total, 0xC408, 1, "h" },
    { &enemy_men_total, sizeof enemy_men_total, 0xC40A, 1, "h" },
};
const uint16_t place_count = sizeof places / sizeof *places;
