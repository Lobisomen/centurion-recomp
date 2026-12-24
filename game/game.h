/* The records, variables and functions of the game. */
#ifndef GAME_H
#define GAME_H

#include "library.h"
#include "../machine.h"

#define TRUE (-1)          /* the game stores it in its flags like this */
#define FALSE 0
#define ARCHIVE_NAVAL_VGA 8
#define WEAPON_COUNT 2
#define GLADIATOR_AVAILABLE 0
#define STYLE_COUNT 4
#define STYLE_ANIMAL 4
#define NO_MENU_ITEM 256
#define MENU_CANCELLED 255
#define MENU_IN_BOX 2
#define NO_GLADIATOR 255
#define ACTION_WHIP 1
#define ACTION_HIT_LEFT 2
#define ACTION_HIT_RIGHT 3
#define ACTION_LIE_WRECKED 5
#define ACTION_SLOW_DOWN 8
#define ACTION_MOVE_LEFT 9
#define ACTION_MOVE_RIGHT 10
#define ACTION_CRASH 11
#define TRIBUTE_LEVEL_MOST 4
#define CONTACT_BODY 16
#define CONTACT_WHEELS 32
#define DRIVER_AGGRESSIVE 0
#define DRIVER_STEADY 1
#define DRIVER_CAUTIOUS 2
#define SOUND_CEREMONY 2
#define BACKGROUND_BATTLEFIELD 1
#define CURSOR_HIDE 0
#define CURSOR_KEEP 2
#define COLOR_BLACK 0
#define COLOR_BLUE 1
#define COLOR_GREEN 2
#define COLOR_RED 4
#define COLOR_LIGHT_GRAY 7
#define COLOR_GRAY 8
#define COLOR_WHITE 15
#define BOX_NOT_FILLED 65535
#define NO_AREA 255
#define MOOD_REBELLIOUS 0
#define MOOD_CONTENT 3
#define EGYPT 2
#define NONE 255
#define FORCE_READY 0
#define FORCE_MOVED 1
#define SHIP_TYPE_COUNT 3
#define BATTLE_MAP_EMPTY 0
#define BATTLE_CELL_BLOCKED 254
#define BATTLE_CELL_OTHER 255
#define UNIT_ORDER_COUNT 3
#define FORMATION_PLACES 17
#define CAVALRY_PLACES 4
#define NO_INVADER 255
#define HEADING_COUNT 16
#define NAVAL_KEY_RETREAT 4
#define MOUSE_LEFT 1
#define MOUSE_RIGHT 2
#define NO_SAVE_SLOT 255
#define SOUND_TITLE 0

typedef struct {
    uint32_t offset;
    uint16_t size;
    char name[13];
    uint8_t flags;
} ArchiveEntry;
typedef struct {
    uint8_t *data;
    uint16_t size;
    ArchiveEntry *entry;
} ArchiveItem;
typedef struct Archive {
    int16_t file;
    ArchiveEntry *entries;
    int16_t size;
} Archive;
typedef struct {
    int16_t left, top, right, bottom;
} Rect;
typedef struct {
    int16_t x, y, radius;
} Circle;
typedef struct Sprite {
    int16_t width;
    int16_t hotspot_x;
    int16_t hotspot_y;
    uint8_t row_bytes;
    uint8_t height;
    uint8_t transparent;
    uint8_t palette;
    uint8_t *pixels;
} Sprite;
typedef struct Surface {
    uint8_t *pixels;
    uint16_t row_bytes;
    uint16_t height;
} Surface;
typedef struct {
    uint16_t name;
    uint8_t number;
    uint8_t bouts_won;
    uint8_t bouts_lost;
    uint8_t status;
    uint8_t style;
    uint8_t weapon;
    uint8_t quality;
    uint8_t unused_09;
} Gladiator;
typedef struct {
    int8_t advance;
    uint8_t next;
    uint8_t picture;
    uint8_t flags;
} MovementStep;
typedef struct {
    MovementStep *movements;
    int16_t x, y;
    uint8_t step;
    uint8_t last_move;
    uint8_t quality;
    uint8_t defeated_step;
    int8_t strength;
    uint8_t unused;
} Fighter;
typedef struct {
    uint16_t color;
    uint8_t y;
    uint8_t unused;
} HallStripe;
typedef struct {
    int16_t x, y;
    uint8_t sprite;
    uint8_t unused;
} HallPart;
typedef struct {
    char *text;
    uint8_t hotkey;
    uint8_t disabled;
    Rect area;
} MenuItem;
typedef struct Menu {
    int16_t left;
    int16_t top;
    int16_t right;
    int16_t bottom;
    int16_t text_color;
    MenuItem *items;
    char *title;
    uint8_t item_count;
    uint8_t one_handle;
    uint16_t active;
} Menu;
typedef struct {
    int8_t x, y;
} FrameOffset;
typedef struct SpriteNode {
    struct SpriteNode *next;
    struct SpriteNode *child;
    Sprite *sprite;
    FrameOffset *frame_offsets;
    int8_t x;
    int8_t y;
    int16_t visible;
    uint8_t frame_count;
    uint8_t frame;
    uint8_t frame_time;
    uint8_t frame_delay;
} SpriteNode;
typedef struct {
    uint16_t distance;
    uint16_t unused_02;
    uint16_t racing;
    int8_t laps;
    uint8_t home;
    uint8_t type;
    uint8_t max_speed;
    uint8_t speed;
    uint8_t pace;
    int8_t swing;
    uint8_t shown_action;
    uint8_t action;
    int8_t wheels;
    int8_t stamina;
    uint8_t wreck_age;
} Chariot;
typedef struct {
    int16_t shown;
    uint16_t now;
} TrackPosition;
typedef struct {
    int16_t x, y;
    uint16_t looks;
} TrackMark;
typedef struct DrawTarget {
    uint16_t *row_offsets;
    uint8_t *pixels;
    int16_t width;
    int16_t height;
    int16_t left;
    int16_t top;
    int16_t right;
    int16_t bottom;
} DrawTarget;
typedef struct {
    uint8_t repeats;
    int8_t prestige;
    int8_t talents;
} EventEffect;
typedef struct {
    uint16_t infantry_full;
    uint16_t cavalry_full;
    uint16_t infantry;
    uint16_t cavalry;
    uint16_t manpower;
    uint16_t manpower_full;
    uint8_t full_tribute;
    uint8_t terrain;
    uint8_t morale;
    uint8_t discipline;
    uint8_t elephants;
    int8_t loyalty;
    int8_t unrest;
    uint8_t income;
    int8_t favor;
    uint8_t tribute;
    uint8_t tribute_level;
    uint8_t agreed_level;
    uint8_t wealth;
    uint8_t status;
    uint8_t tactics;
    uint8_t was_lost;
    uint8_t legions_raised;
    uint8_t status_turns;
    uint8_t distance;
    uint8_t unused_1f;
} Province;
typedef struct {
    uint32_t enemies_killed;
    uint32_t legionaries_killed;
    uint32_t enemy_ships_sunk;
    uint32_t roman_ships_sunk;
    uint32_t tribute;
    uint32_t bets_won;
    uint32_t plunder;
} CampaignTotals;
typedef struct {
    int16_t battles, battles_won;
    int16_t sea_battles, sea_battles_won;
    int16_t games_sponsored;
    int16_t races, races_won;
    int16_t alliances;
} CampaignCounts;
typedef struct {
    uint16_t ships[SHIP_TYPE_COUNT];
    uint8_t sea_zone;
    uint8_t home_province;
    uint8_t status;
    uint8_t legion;
    uint8_t men_per_ship;
    uint8_t unused_0b;
} Fleet;
typedef struct {
    char name[6];
    uint16_t infantry;
    uint16_t cavalry;
    uint8_t number;
    uint8_t morale;
    uint8_t province;
    uint8_t type;
    uint8_t status;
    uint8_t met_elephants;
    uint8_t commander;
    uint8_t fleet;
    uint8_t home_province;
    uint8_t unused_13;
} Legion;
typedef struct {
    uint16_t name;
    uint8_t leadership;
    uint8_t voice_range;
    uint8_t status;
    uint8_t unused_05;
} Commander;
typedef struct {
    uint8_t wandering;
    uint8_t area;
    int16_t nation;
    uint16_t cavalry;
    uint16_t infantry;
    uint16_t active;
    uint8_t elephants;
    uint8_t discipline;
    uint8_t morale;
    uint8_t unused_0d;
} Invader;
typedef struct {
    char name[13];
    uint8_t price;
} ShipOffer;
typedef struct {
    int8_t row, column;
} BattleCell;
typedef struct {
    int16_t strength;
    BattleCell cell;
    uint16_t must_turn;
    uint8_t orders[UNIT_ORDER_COUNT];
    uint8_t animation;
    uint8_t kind;
    uint8_t side;
    int8_t morale;
    uint8_t condition;
    uint8_t facing;
    uint8_t step;
    uint8_t action;
    uint8_t next_action;
} BattleUnit;
typedef struct {
    uint16_t nation;
    uint16_t cavalry;
    uint16_t infantry;
    uint16_t active;
    uint8_t elephants;
    uint8_t discipline;
    uint8_t morale;
    uint8_t unused_0b;
} EnemyArmy;
typedef struct {
    uint16_t name;
    uint16_t orders[UNIT_ORDER_COUNT];
    uint16_t charges_later;
} BattlePlan;
typedef struct {
    uint16_t name;
    BattleCell places[FORMATION_PLACES];
    BattleCell origins[2];
    uint8_t cavalry_places[CAVALRY_PLACES];
} Formation;
typedef struct {
    int16_t place;
    uint16_t picture;
    uint8_t step, animation;
} BattleDraw;
typedef struct BattlePictures {
    int16_t first_picture;
    Sprite *sprites;
    char name[4];
    uint8_t *colors;
} BattlePictures;
typedef struct {
    int8_t x[SHIP_TYPE_COUNT][HEADING_COUNT];
    int8_t y[SHIP_TYPE_COUNT][HEADING_COUNT];
} RampPlaces;
typedef struct {
    uint8_t province;
    uint8_t kind;
    char name[18];
} ManualPlace;
typedef struct {
    uint16_t red, green, blue;
} WaterColor;
typedef struct {
    uint16_t name;
    uint8_t memory_chain;
    uint8_t unused_03;
    uint16_t loaded;
    Surface *surface;
} BackgroundFile;
typedef struct {
    char *text;
    int16_t x;
} ColumnHeading;
typedef struct {
    uint16_t name;
    uint16_t archive;
} SoundFile;
typedef struct SoundSlot {
    uint8_t *sound;
    uint8_t used;
    uint8_t number;
} SoundSlot;
typedef struct Font {
    uint8_t *widths;
    uint8_t *tops;
    uint8_t *pixels;
    uint8_t height;
    uint8_t line_spacing;
    uint8_t letter_spacing;
    uint8_t wide;
} Font;
typedef struct {
    uint16_t heading, names;
} Credit;

/* Variables, in the order of their places in the original. data.c has their starting values. */
extern uint32_t timer_ticks;
extern uint32_t timer_started_at[16];
extern uint8_t driver_sound_on;        /* sound_on, as the sound driver knows it */
extern uint8_t arrows_held;
extern uint8_t arrow_last;
extern uint8_t shift_keys;
extern uint8_t arrow_repeats;
extern uint8_t arrow_bits[11];
extern uint16_t mouse_button;
extern uint16_t mouse_click_count;
extern Point mouse_position;
extern int16_t mouse_present;
extern Rect mouse_limits;
extern uint16_t random_state[2];
extern char *rebellion_words[6];
extern char *rebels_words[3];
extern char *revolt_words[3];
extern char no_data_memory_text[16];
extern char no_dos_memory_text[15];
extern BackgroundFile background_files[5];
extern uint32_t archive_signature;
extern char *disk_names[3];
extern char *archive_names[10];
extern uint8_t archive_disks[10][2];
extern char *difficulty_names[5];
extern uint8_t difficulty[4];
extern Menu game_menu;
extern Menu difficulty_menu;
extern Menu fight_menu;
extern Menu fight_level_menu;
extern Point cursor_position;
extern Sprite *cursor_shape;
extern uint16_t cursor_visible;
extern uint8_t cursor_stack_count;
extern uint16_t two_floppy_drives;
extern uint16_t runs_from_floppy;
extern char *program_file_name;
extern int8_t games_chance[2];
extern uint8_t games_province;
extern uint16_t games_wanted[2];
extern uint16_t event_happened[19];
extern EventEffect event_effects[19];
extern char *event_words[6];
extern char *event_texts[19];
extern char *fleet_names[7];
extern Fleet fleets[7];
extern MenuItem ship_type_items[4];
extern MenuItem fleet_items[4];
extern Menu fleet_menu;
extern Menu ship_type_menu;
extern ShipOffer ship_offers[3];
extern uint16_t fleet_button_was_up;
extern int16_t ships_ordered[3];
extern uint16_t amphitheatre_built;
extern int16_t last_show_turn;
extern int16_t last_race_turn;
extern Menu province_games_menu;
extern Menu rome_games_menu;
extern uint8_t province_games_prices[4];
extern char *games_too_dear_text;
extern char *games_held_text;
extern Legion legions[13];
extern Commander commanders[24];
extern uint16_t legion_infantry_full[3];
extern uint16_t legion_cavalry_full[3];
extern Point map_places[37];
extern Rect force_list_area;
extern char *force_status_names[3];
extern Menu force_menu;
extern uint16_t force_list_shown;
extern Menu legion_menu;
extern Menu legion_type_menu;
extern char *province_short_names[27];
extern char *legion_type_names[3];
extern char legion_list_text[18];
extern char legion_too_dear_text[52];
extern uint8_t legion_prices[3];
extern uint8_t *map_rows[200];
extern uint8_t palace_guard_x[28];
extern Rect end_turn_button;
extern Rect year_box;
extern Point province_fill_places[27];
extern uint8_t invasion_chance[5][7];
extern uint8_t random_invasion_chance[6];
extern uint8_t great_nation_area[7];
extern uint8_t great_nation_province[7];
extern uint8_t sea_zone_distance[10];
extern char *invasion_words[11];
extern uint16_t foreign_fleet_type[3];
extern uint16_t foreign_fleet_size[3];
extern uint8_t great_invasion_chance;
extern char *continue_text;
extern MenuItem yes_no_items[2];
extern Menu yes_no_menu;
extern char story_quote[2];
extern Rect story_rest;
extern uint8_t sound_on;
extern uint8_t sound_driver_number;
extern uint16_t sound_present;
extern uint8_t sound_playing;
extern SoundFile sound_files[21];
extern char *answer_kind_names[17];
extern uint8_t answer_kind_keys[17];
extern MenuItem talk_items[3];
extern Menu talk_menu;
extern uint8_t talk_rank_needed[27];
extern uint8_t talk_reputation_needed[27];
extern uint8_t talk_tribute_limit[27];
extern uint8_t answer_kinds[62];
extern uint8_t answer_columns[62];
extern uint16_t talk_answers[27];
extern uint8_t talk_reaction_columns[27];
extern uint16_t talk_reactions[27];
extern char *answer_texts[61];
extern char *rebel_words[4];
extern char talk_file[10];
extern char leader_file[12];
extern char roman_too_large[6];
extern char *roman_ones[10];
extern char *roman_tens[10];
extern char *roman_hundreds[10];
extern uint16_t screen_page;
extern uint8_t map_links[37][8];
extern char *area_names[37];
extern Province provinces[27];
extern Point battle_place;
extern uint8_t province_list_order[27];
extern char *mood_names[4];
extern Menu province_menu;
extern ColumnHeading province_list_headings[4];
extern char *province_status_names[5];
extern char *hidden_village_text;
extern uint8_t landscape_horizon[27];
extern uint8_t clear_sky_chance[27];
extern char land_file[11];
extern char horizon_file[11];
extern char sky_file[10];
extern int16_t prestige;
extern int16_t rank_prestige[8];
extern uint8_t rank_legions[9];
extern uint8_t rank_fleets[9];
extern uint8_t rank;
extern char *rank_names[9];
extern Menu rome_menu;
extern char save_signature[4];
extern char save_name[6];
extern char choose_slot_text[23];
extern char game_description_text[25];
extern char choose_game_text[22];
extern Menu save_menu;
extern Rect save_list_area;
extern char *save_disk_text;
extern char *program_disk_text;
extern char disk_name[3];
extern char *leader_names[27];
extern uint16_t wealth_names[4];
extern uint16_t army_size_names[4];
extern char *army_courage_names[4];
extern uint8_t usual_tribute;
extern Menu tribute_menu;
extern Menu tribute_policy_menu;
extern uint8_t picture_palettes[33][16];
extern char *display_option_names[5];
extern uint16_t display_option_kinds[5];
extern char *sound_option_names[8];
extern uint8_t sound_option_drivers[8];
extern uint16_t view_color;
extern uint16_t menu_color;
extern uint16_t text_erase_color;
extern uint16_t treasury;
extern uint16_t turn_number;
extern uint8_t reputation;
extern Sprite **sprite_places[14];
extern char panel_file_name[6];
extern char *locked_archive_names[7];
extern char *place_detail_names[7];
extern char *place_kind_names[4];
extern char archive_key[6];
extern uint8_t locked_name_lengths[7];
extern char *title_lines[9];
extern Credit credits[19];
extern WaterColor title_water_colors[5];
extern uint16_t title_water_screen_colors[5];
extern uint32_t title_water_moved_at;
extern uint8_t title_water_step;
extern uint8_t unit_front[4];
extern uint8_t unit_depth[4];
extern uint8_t attack_resistance[3][3][4];
extern uint8_t attack_strength_per_throw[3];
extern uint8_t charge_limits[17];
extern uint16_t battle_first_picture[84];
extern uint8_t battle_animation_steps[84];
extern uint8_t unit_animations[5][4][4];
extern uint8_t *battle_frames[84];
extern FrameOffset *battle_frame_offsets[84];
extern uint8_t unit_first_animation[4][2];
extern uint8_t battle_action_after[5];
extern uint8_t enemy_colors[16];
extern uint8_t uniform_colors[27];
extern BattlePictures battle_pictures[7];
extern Menu formation_menu;
extern Menu battle_plan_menu;
extern uint8_t elephant_rows[5][6];
extern uint8_t elephant_columns[5];
extern uint16_t enemy_unit_count;
extern uint16_t roman_unit_count;
extern uint16_t cohort_minimum[4];
extern int8_t turn_rows[4][4];
extern int8_t turn_columns[4][4];
extern char *courage_names[4];
extern Rect battle_buttons[4];
extern char *battle_button_names[7];
extern char *cohort_name;
extern BattleCell near_steps[12];
extern char *unit_kind_names[4];
extern uint16_t courage_colors[4];
extern uint8_t *battle_plan_orders;
extern Formation *formations[5];
extern BattlePlan battle_plans[5][5];
extern uint8_t formation_chances[6][4][5];
extern uint8_t *enemy_plan_chances[6][5];
extern char *battle_report_words[25];
extern Point arena_corner;
extern uint16_t fighter_files_right[2];
extern uint16_t fighter_files_left[5];
extern HallStripe hall_stripes[16];
extern HallPart hall_parts[14];
extern char *training_names[4];
extern char *hunger_names[4];
extern char *training_price;
extern MenuItem training_items[4];
extern Menu training_menu;
extern Gladiator gladiators[13];
extern Rect thumb_up_area;
extern Rect thumb_down_area;
extern uint8_t defeated_step_right[2];
extern uint8_t defeated_step_left[5];
extern uint16_t movements_right[2];
extern uint16_t movements_left[5];
extern uint8_t careful_moves[10];
extern uint8_t mixed_moves[10];
extern uint8_t crowd_sounds[3];
extern uint8_t arena_reaction;
extern SpriteNode chariot_parts[48];
extern uint16_t chariot_part_visible[12];
extern uint8_t *chariot_part_sprites[4];
extern uint8_t chariot_first_sprite[4];
extern uint8_t wreck_first_sprite[4];
extern SpriteNode *chariot_nodes[4];
extern Rect track_area;
extern Rect whole_screen;
extern FrameOffset *wreck_offsets[3];
extern uint16_t track_scroll;
extern Point ceremony_ground;
extern int8_t ceremony_wave_times[5];
extern int16_t ceremony_flame_step;
extern uint16_t driver_box_colors[4];
extern uint8_t chariot_full_stamina[3];
extern uint8_t ram_chance[3];
extern uint8_t race_odds[3];
extern uint8_t chariot_prices[3];
extern uint8_t driver_box_sprite[3];
extern uint8_t chariot_full_wheels[3];
extern char *chariot_type_names[3];
extern char *driver_temper_names[3];
extern char *race_too_dear_text;
extern char *race_place_texts[4];
extern char *race_leave_text;
extern char *race_not_finished_text;
extern char *driver_color_names[3];
extern char *driver_bribed_text;
extern char *physician_text;
extern char *gods_text;
extern char *only_once_text;
extern Menu chariot_menu;
extern Menu race_menu;
extern Menu bet_menu;
extern Menu cheat_menu;
extern int16_t drivers_turn;
extern int8_t rival_level_changes[4];
extern Point track_corners[72];
extern Point driver_box_places[4];
extern Point steering_mouse;
extern uint8_t player_steering;
extern uint8_t curve_loss[20];
extern Rect contact_areas[6];
extern Rect chariot_body;
extern Rect chariot_wheels;
extern uint8_t medics_drop_pictures[28];
extern uint8_t medics_carry_pictures[26];
extern FrameOffset medics_drop_offsets[28];
extern FrameOffset medics_carry_offsets[26];
extern char rival_level;
extern uint8_t held_action[4];
extern uint8_t held_action_time[4];
extern uint16_t mark_lowest_rows[16];
extern char *epilogue_text;
extern uint8_t ship_capacity[3];
extern uint8_t ship_start_condition[3];
extern int8_t enemy_courage_bonus[4];
extern int8_t roman_courage_bonus[4];
extern char *report_words[8];
extern int8_t steer_towards[16];
extern int8_t course_weight_x[16];
extern int8_t course_weight_y[16];
extern int8_t course_side[16];
extern int8_t oar_first_frame[16];
extern int8_t ship_move_step[7];
extern uint8_t ship_move_delay[7];
extern uint8_t ship_boards[2];
extern uint8_t ramp_direction[2][16];
extern RampPlaces ramp_places[2];
extern int8_t ramp_end_x[8];
extern int8_t ramp_end_y[8];
extern char *boarding_words[8];
extern uint8_t speed_sounds[5];
extern void **shape_places[5];
extern uint8_t shape_sizes[5];
extern Point ship_start[2];
extern char *ship_type_names[3];
extern uint8_t ship_type_keys[3];
extern MenuItem flagship_items[3];
extern Menu flagship_menu;
extern uint16_t water_screen_colors[11];
extern WaterColor water_colors[11];
extern char *ship_files[3];
extern uint32_t water_moved_at;
extern uint8_t water_steps[2];
extern uint8_t ship_speeds[3][5];
extern uint8_t ship_turn_delay[3];
extern uint8_t ship_speed_delay[3];
extern char *ship_speed_names[5];
extern int16_t heading_steps_x[16];
extern int16_t heading_steps_y[16];
extern int8_t long_shot_frame[2];
extern uint8_t long_shot_damage[2][4];
extern uint8_t close_shot_chance[2][4];
extern int8_t long_shot_lead[16];
extern int8_t fire_frame[2];
extern uint8_t heading_circles[16];
extern uint8_t type_circles[3];
extern int8_t close_shot_circle_x[16];
extern int8_t close_shot_circle_y[16];
extern uint8_t close_shot_circle_radius[16];
extern uint8_t escape_flags[2];
extern int8_t outwards_after[2];
extern int8_t outwards_before[2];
extern Rect ship_hull[3];
extern int16_t sinking_picture_count[3];
extern char *sinking_file;
extern uint8_t sinking_file_letters[3];
extern Sprite *shark_sprites;
extern int8_t back_off_x[16];
extern int8_t back_off_y[16];
extern uint8_t ship_hit_chance[4][3];
extern uint8_t sunk_ship_hit_chance[4][3];
extern uint8_t flagship_throws[4];
extern char *display_problem_names[7];
extern uint8_t graphics_by_display[5];
extern uint16_t display_kind;
extern uint16_t display_problem;
extern DrawTarget visible_screen;
extern uint16_t ega_backgrounds_start;
extern uint8_t tandy_more_pages;
extern uint16_t draw_color;
extern uint16_t graphics_display;
extern Sprite letter_sprite;
extern Font font;
extern uint16_t text_color;
extern uint8_t right_masks[8];
extern uint8_t left_masks[8];
extern uint8_t sprite_mask_color;
extern uint8_t sprite_mask[256];
extern Font normal_font;
extern Font small_font;
extern char fight_level_title[40];
extern uint8_t cursor_stack[30];
extern Surface cursor_background;
extern Point *fill_places;
extern uint8_t zone_fleets_ready;
extern uint8_t zone_fleets[3];
extern uint8_t roman_fleet_total;
extern uint8_t province_legions[12];
extern uint8_t legion_total;
extern uint8_t province_legions_ready;
extern SoundSlot sound_slots[4];
extern char save_slot_descriptions[9][49];
extern char save_file_names[9][13];
extern char save_description[49];
extern char save_found_signature[4];
extern uint8_t battle_terrain;
extern uint16_t battle_draw_count;
extern BattleDraw battle_draw_list[36];
extern uint16_t battle_draw_order[36];
extern uint16_t battle_next_unit;
extern uint8_t battle_quiet_rounds;
extern uint8_t battle_still_rounds[2];
extern uint8_t opponent_gladiator;
extern uint8_t player_gladiator;
extern Fighter right_fighter;
extern int16_t blows_landed;
extern int16_t crowd_cheers;
extern int16_t crowd_mood;
extern int16_t blows_parried;
extern int16_t crowd_noise;
extern int16_t crowd_boos;
extern Fighter left_fighter;
extern uint16_t chariot_in_view;
extern TrackMark track_marks[10];
extern uint16_t others_in_view;
extern uint16_t physician_hired;
extern int16_t gods_invoked;
extern uint8_t drivers_bribed;
extern uint16_t talents_after_bet;
extern uint8_t driver_speed[4];
extern uint8_t driver_skill[4];
extern uint8_t shark_frame[2];
extern int16_t shark_x[2];
extern int16_t shark_y[2];
extern uint16_t screen_rows[200];            /* where each row of the screen begins */
extern char file_buffer[5120];            /* also holds a saved game */
extern char roman_text[13];
extern uint8_t last_key;
extern uint8_t chosen_area;
extern CampaignTotals campaign_totals;
extern Surface backgrounds[5];
extern uint8_t *background_memory;
extern uint16_t *plane_sizes;
extern uint16_t plane_block_size;
extern int16_t sprite_count;
extern DrawTarget draw_target;
extern Sprite *pointer_sprite;
extern uint8_t start_drive;
extern Sprite *ship_type_sprites[3];
extern Sprite *fleet_more_sprite;
extern Sprite *fleet_less_sprite;
extern Sprite *roman_fleet_sprite;
extern Sprite *fleet_target_sprite;
extern Sprite *foreign_fleet_sprite;
extern Sprite *panel_frame;
extern CampaignCounts campaign_counts;
extern Sprite *legion_sprite;
extern Sprite *legion_at_sea_sprite;
extern Sprite *legion_target_sprite;
extern Sprite *palace_sprites;
extern Sprite *invader_sprite;
extern Invader invaders[14];
extern Sprite *menu_button_sprite;
extern int16_t story_y;
extern DrawTarget hidden_screen;
extern Sprite *queen_sprites;
extern Sprite *talk_window_sprites;
extern Sprite *mood_sprites;
extern uint8_t battle_commander;
extern uint16_t battle_fears_elephants[2];
extern BattleUnit *battle_units;
extern uint16_t battle_unit_count;
extern uint16_t *battle_strength_left;
extern uint8_t battle_commander_unit;
extern EnemyArmy enemy_army;
extern uint8_t battle_start_sound;
extern uint8_t battle_sound;
extern uint8_t enemy_formation;
extern uint8_t roman_formation;
extern uint8_t enemy_plan;
extern uint8_t roman_plan;
extern uint8_t enemy_charges_later;
extern uint8_t *battle_map;
extern uint16_t battle_side_moved[2];
extern Sprite *arena_sprites;
extern Sprite *fighter_sprites[2];
extern Sprite *gladiator_sprites;
extern Sprite *chariot_sprites;
extern Chariot chariots[4];
extern Sprite *lap_sprites;
extern Point *track_map;
extern TrackPosition track_positions[4];
extern uint16_t finish_times[4];
extern uint16_t race_clock;
extern uint16_t stamina_changed_at[4];
extern uint16_t race_over;
extern uint16_t player_speed_changed;
extern uint16_t player_stamina_changed;
extern uint16_t laps_changed;
extern Point chariot_positions[4];
extern uint8_t chariot_contacts[6][2];
extern char laps_driven;
extern Sprite *medic_sprites;
extern Sprite *ceremony_sprites;
extern Sprite ceremony_picture;
extern int16_t ceremony_loaded;
extern int16_t race_bet;
extern uint8_t driver_temper[4];
extern uint16_t player_wheels_changed;
extern int8_t ship_courage[2];
extern int8_t ship_bearing[2];
extern Point ship_positions[2];
extern uint8_t ship_type[2];
extern uint8_t speed_name_time;
extern uint16_t roman_hit_remainder[3];
extern uint16_t ship_men[2];
extern uint16_t ship_distance;
extern uint16_t ramming_ship;
extern uint16_t losses_delay;
extern int8_t ship_heading[2];
extern int8_t ship_speed[2];
extern int8_t ship_speed_setting[2];
extern int8_t ship_condition[2];
extern int8_t ship_oar_frame[2];
extern int8_t long_shot_state[2];
extern int8_t speed_input[2];
extern int8_t steering_input[2];
extern Point ship_fraction[2];
extern uint8_t ship_burning[2];
extern Sprite *ship_sprites[2];
extern Sprite *oar_sprites[2];
extern uint8_t ramp_time[2];
extern Sprite *smoke_sprites;
extern Sprite *missile_sprites;
extern int8_t *ship_circle_x;
extern int8_t *ship_circle_y;
extern int8_t *ship_circle_radius;
extern int8_t *ship_bow_x;
extern int8_t *ship_bow_y;
extern Sprite *flag_sprites;
extern int8_t close_shot_state[2];
extern int16_t close_shot_steps[2];
extern int16_t long_shot_steps[2];
extern int8_t missile_heading[4];
extern Point missile_positions[4];
extern Point missile_fraction[4];
extern Rect ship_bounds[2];
extern uint16_t hits_on_enemy;
extern uint16_t hits_on_romans;
extern uint16_t roman_ship_total;
extern uint16_t enemy_ship_total;
extern uint16_t roman_men_total;
extern uint16_t enemy_men_total;

#include "../lowlevel/lowlevel.h"

/* archive.c */
int16_t archive_load_to(char *name, Archive *archive, uint8_t *to);
int16_t archive_open(uint16_t number, Archive *archive);
void archive_read_size(Archive *archive, uint32_t *size);
void archive_close(Archive *archive);
int16_t archive_load(char *name, Archive *archive, ArchiveItem *item);
ArchiveEntry *archive_seek(char *name, Archive *archive, ArchiveItem *item);
ArchiveEntry *archive_find(char *name, ArchiveEntry *entries, uint16_t first, uint16_t last);
void archive_item_free(ArchiveItem *item);

/* arena.c */
void arena_release_candidates(uint8_t *candidates);
void arena_choose_move(uint8_t gladiator);
void gladiator_replace(uint16_t gladiator);
void arena_place_fighters(uint8_t right, uint8_t left);

/* arenadra.c */
void arena_draw_hall(void);
void arena_draw_gladiator(uint16_t place, uint16_t gladiator, int16_t faces_right);
void arena_draw_crowd_mood(int16_t mood);
void arena_draw_fighters(void);
void arena_draw_fighter_strength(int16_t on_the_right);
void arena_draw_strength(int16_t strength, uint16_t on_the_right);

/* arenafig.c */
void arena_fight(uint8_t opponent);
void crowd_mood_change(int16_t change);
void fighter_strike(Fighter *attacker, Fighter *defender);
void arena_finish(uint8_t player, uint8_t opponent);

/* arenamen.c */
int16_t arena_choose_fighters(void);
uint8_t arena_choose_gladiator(uint8_t candidates[6]);

/* arenarun.c */
void arena_run(void);

/* battledr.c */
void battle_unit_animate(uint16_t unit);
void battle_draw_add(uint16_t unit, uint16_t advance);
void battle_draw_clear(void);
void battle_draw_arrange(void);
void battle_draw_units(void);
void battle_draw(void);
void battle_draw_background(void);
void battle_draw_sort(uint16_t *numbers, int16_t first, int16_t last);
void battle_draw_buttons(void);
void battle_draw_orders(uint16_t unit);
void battle_draw_voice_range(uint16_t unit);
void battle_mark_square(int16_t row, int16_t column);
void battle_draw_unit_info(uint16_t unit);

/* battlema.c */
void battle_map_block(int16_t row, int16_t column);
void battle_cell_place(BattleCell *result, uint8_t side, BattleCell *offset, BattleCell *base);
void battle_cell_from_screen(Point *screen, BattleCell *cell);
void battle_cell_to_screen(BattleCell *cell, Point *screen);
uint8_t battle_unit_obstacle(BattleUnit *unit, uint16_t number);
uint8_t battle_unit_opponent(BattleUnit *unit);
void battle_unit_look(uint16_t unit, uint8_t facing, uint8_t *contents);
void battle_unit_put(uint16_t unit);
void battle_unit_lift(uint16_t unit);
uint8_t battle_unit_near(BattleCell *cell);
void battle_unit_center(uint8_t kind, uint8_t facing, BattleCell *cell, Point *center);

/* battlemo.c */
void battle_unit_charge(uint16_t unit);
bool battle_unit_find_way(uint16_t number);
bool battle_unit_is_blocked(uint16_t number);
void battle_side_form_up(uint8_t facing, uint8_t side, uint8_t formation);
void battle_unit_turn(uint16_t unit);
int16_t battle_unit_march(uint16_t unit);
void battle_unit_run_wild(uint16_t unit);

/* battleor.c */
int16_t battle_orders_take(void);
int16_t battle_orders_change(void);
void battle_unit_order_retreat(uint16_t unit, uint8_t step);
void battle_unit_order_charge(uint16_t unit, uint8_t step);
void battle_orders_show(void);

/* battleru.c */
void battle_interrupt(void);
int16_t land_battle_run(uint16_t province, uint16_t legion, uint16_t invader);
int16_t battle_finish(uint16_t province, uint16_t legion);

/* battlese.c */
int16_t battle_pictures_load(uint16_t province);
void battle_pictures_free(void);
int16_t battle_prepare(uint16_t province, uint16_t legion);
int16_t battle_armies_create(uint16_t legion);

/* chariotr.c */
void track_marks_scatter(void);
void chariot_act(int16_t chariot, int16_t old_y);
int16_t chariot_speed_up(uint16_t chariot, uint16_t amount);
int16_t chariot_slow_down(uint16_t chariot);
int16_t chariot_move_right(uint16_t chariot);
int16_t chariot_move_left(uint16_t chariot);
void chariot_hit(uint16_t chariot, uint16_t area);
void chariot_ram_area(uint16_t chariot, uint16_t area);
void chariot_ram(uint16_t chariot, uint16_t other, uint16_t wheels);
void chariot_show_driver(uint16_t chariot, int16_t picture);
int16_t chariot_scroll(uint16_t chariot);
void chariot_set_type(uint8_t type, uint16_t chariot);
void chariot_parts_set(SpriteNode *node, uint8_t *sprites, uint8_t *part);
void chariots_take_curves(void);
void chariot_damage_wheels(uint16_t chariot, int8_t amount);
void chariot_tire(uint16_t chariot, int8_t amount);
void chariot_find_contacts(uint16_t chariot);
void driver_create(uint16_t chariot);
void drivers_decide(void);
int16_t driver_attack_right(uint16_t chariot);
int16_t driver_attack_left(uint16_t chariot);

/* cursor.c */
void cursor_move(int16_t x, int16_t y);
int16_t cursor_reserve_background(void);
void cursor_show(void);
void cursor_hide(void);
void cursor_push(int16_t change);
void cursor_pop(void);
void cursor_set_shape(Sprite *shape);
bool cursor_is_over_picture(void);

/* glide.c */
enum { GLIDE_MOST = 36 };
typedef struct {
    const Sprite *sprite;
    float x, y;                         /* of its hotspot, in columns and rows of the screen */
} GlidePicture;
void glide_begin_battle(void);
void glide_from_line(void);
void glide_note_unit(uint16_t unit);
bool glide_round(void);
void glide_end(void);
bool glide_is_on(void);
uint16_t glide_battle(void);
int glide_pictures(GlidePicture pictures[GLIDE_MOST]);
int16_t glide_rows(void);
GlidePicture battle_draw_picture(uint16_t entry);
void elephant_place(GlidePicture *picture, const BattleDraw *entry);
bool enemies_are_barbarians(void);
int marching_head(int direction, int pose);

/* between.c */
void between_prepare(void);
const Sprite *picture_between(uint16_t picture);
uint16_t picture_after(uint16_t picture);
typedef struct {
    const Sprite *between;              /* the picture between two others, or NULL */
    float between_x, between_y;         /* its place, from that of the picture before */
    float x, y;                         /* how much further the unit stands in the second picture, if both are drawn at the same place */
} TurnStep;
bool turn_between(uint16_t before, uint16_t now, TurnStep *step);

/* shipglid.c */
void ship_glide(uint16_t ship, uint16_t ticks);
void ships_glide_begin(void);
void ships_glide_record(void);
void ships_glide_show(void);
void ships_glide_end(void);
void sea_battle_draw(const Sprite *sprite, int16_t x, int16_t y);
void sea_battle_draw_on_ship(const Sprite *sprite, int16_t x, int16_t y, uint16_t ship);
void sea_battle_draw_shot(const Sprite *sprite, uint16_t missile, int16_t step, int16_t left, uint8_t ticks);
bool ships_glide(void);
int ships_glide_pictures(GlidePicture pictures[GLIDE_MOST]);

void sea_draw(int16_t left, int16_t top, int16_t right, int16_t bottom);
void sea_end(void);
void unit_box_begin(void);
void unit_box_draw(uint16_t unit);
void unit_box_keep(void);
bool unit_box_stays(void);
void unit_box_close(void);
enum { ALL_PROVINCES = 0xff };
void help_set_province(uint8_t province);
void help_open(Menu *for_menu);
void help_close(void);
void help_hide(void);
void help_follow(void);
void help_follow_item(uint16_t item);

/* dialog.c */
void message_show(char *text);
void message_show_about(char *text, char *about);
int16_t question_ask(char *text);

/* difficul.c */
void difficulty_tune(void);

/* disk.c */
void game_quit(int16_t code);
void drives_detect(void);
void program_disk_wait(void);

/* draw.c */
int16_t flood_memory_reserve(void);
void flood_memory_free(void);
void flood_fill(int16_t x, int16_t y, uint16_t color);
void draw_panel(int16_t x, int16_t y);
void draw_box(int16_t left, int16_t top, int16_t right, int16_t bottom, uint16_t color);
void draw_frame(int16_t left, int16_t top, int16_t right, int16_t bottom, uint16_t color);
void draw_shadow(int16_t left, int16_t top, int16_t right, int16_t bottom);

/* ending.c */
void ending_show(void);
void ending_summary_show(void);

/* events.c */
void event_happen(uint16_t tribute);

/* fleetord.c */
void fleet_build(uint8_t province);
void fleet_order_ships(uint16_t fleet, uint16_t type, uint16_t ships_before);
uint16_t fleet_panel_choose(Menu *menu);
void fleet_ships_draw(int16_t fleet);
uint8_t fleet_choose(uint8_t sea_zone);
void fleet_list_show(void);

/* forces.c */
int16_t foreign_fleet_off_coast(uint8_t province);
uint8_t fleets_in_zone(uint8_t sea_zone);
uint16_t legion_fit_aboard(int16_t fleet, int16_t legion, uint16_t *cavalry, uint16_t *infantry);
uint8_t legions_in_province(uint8_t province);
void legion_destroy(uint16_t legion);
void great_nation_invade(void);
void invader_create_random(void);
void invader_create(uint16_t slot, uint16_t province, uint16_t nation);
void invader_embark(uint16_t slot);
void fleets_disband_foreign(uint16_t home_province);
void fleets_rebuild_foreign(uint16_t home_province);
void foreign_fleet_man(uint16_t fleet);

/* forcevie.c */
void fleet_panel_draw(uint16_t type);
uint16_t fleet_panel_key(Menu *menu);
void fleet_list_draw(uint8_t sea_zone, char *title);
void fleet_draw_row(uint8_t fleet, int16_t y);
void fleet_box_draw(uint8_t fleet);
void legion_list_draw(uint8_t province, char *title);
void legion_draw_row(uint8_t legion, int16_t y, int16_t in_list);
void legion_box_draw(uint8_t legion);
void force_list_close(void);

/* game.c */
void game_run(int16_t count, char *words[]);

/* gamemenu.c */
int16_t game_menu_choose(void);

/* games.c */
void games_ask(void);
void province_games_choose(uint8_t province);
int16_t rome_games_choose(void);

/* heap.c */
void *heap_reserve(uint16_t size);
void *heap_reserve_cleared(uint16_t count, uint16_t size);
void heap_free(void *block);
void show_failure(char *what, uint16_t size);

/* input.c */
uint8_t key_wait(void);

/* invasion.c */
int16_t invaders_fight_at_sea(uint8_t sea_zone, uint8_t fleet);
int16_t invaders_fight_on_land(uint16_t province, uint16_t legion);
void invasion_announce(uint16_t invader, uint16_t area, uint16_t number, char *name);
void invader_advance(uint16_t invader);
void fleet_retreat(uint8_t fleet);

/* landbatt.c */
void battle_unit_fight(uint16_t unit);
uint16_t battle_attack_losses(BattleUnit *attacker, BattleUnit *defender);
void battle_apply_losses(void);
void battle_side_lose_courage(uint8_t side);
void battle_unit_lose_patience(uint16_t unit, uint16_t round);
uint8_t battle_unit_morale(uint16_t unit);
void battle_unit_set_action(uint16_t unit, uint8_t action);
void battle_side_give_orders(uint8_t side, BattlePlan *plan);
void battle_units_add(int16_t count, int16_t unit_size, uint8_t kind, uint8_t facing, uint8_t side, uint8_t morale);
uint8_t battle_order_towards(uint16_t unit, uint8_t row, uint8_t column);
void battle_unit_retreat(uint16_t unit);
int16_t battle_unit_hears_commander(uint16_t unit);
uint16_t battle_command(void);
int16_t battle_is_over(void);

/* landscap.c */
void landscape_show(uint8_t province);
void landscape_draw(uint8_t province, Archive *archive);
void rome_draw(void);

/* legionor.c */
int16_t legion_embark(uint8_t fleet, uint8_t legion, uint8_t province);
uint8_t legion_choose(uint8_t area, int16_t moved_too);
void legion_upgrade(uint8_t legion);
int16_t legion_orders_give(void);
void legion_list_show(void);
int16_t legion_raise(uint8_t province, uint16_t type);
void legion_reinforce(uint8_t province, uint8_t legion);
void legion_orders_draw(void);
void legion_appoint_commander(uint16_t legion);

/* manualqu.c */
int16_t manual_question_ask(void);

/* mapview.c */
void map_draw_fleets(void);
void map_draw_legions(void);
void map_show(uint8_t area);
void map_draw_year(int16_t turn);
void map_draw_end_turn(void);
void map_draw_invaders(void);
uint8_t map_area_at(int16_t x, int16_t y);

/* mathutil.c */
uint16_t distance_between(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
uint16_t square_root(uint32_t value, uint16_t *steps);

/* menu.c */
uint16_t menu_choose(Menu *menu, uint16_t item);
uint16_t menu_item_at(Menu *menu, Point *point);
uint16_t menu_item_for_key(Menu *menu, uint8_t key);
void menu_enable(Menu *menu);
void menu_disable(Menu *menu);
void menu_draw(Menu *menu, uint16_t background);
void menu_draw_handles(Menu *menu);
void menu_erase_handles(Menu *menu);
void menu_draw_item(Menu *menu, uint16_t item, int16_t selected);
uint16_t menu_choose_by_key(Menu *menu, uint16_t item);

/* moves.c */
void fleet_sail(uint8_t fleet);
void legion_march(uint8_t legion);

/* navalbat.c */
void enemy_ship_decide(void);
void ship_move(uint16_t ship);
void naval_battle_reset(void);
uint16_t naval_keys(void);
void ship_steer(uint16_t ship);
void ship_change_speed(uint16_t ship);
int16_t heading_dx(uint16_t heading);
int16_t heading_dy(uint16_t heading);
uint8_t heading_to(Point *from, Point *to);
void ship_fire_long(uint16_t ship);
void ship_fire_close(uint16_t ship);
void missile_move(uint16_t missile, int16_t distance);
int16_t ships_touch(void);
void ship_update_bounds(int16_t ship);
void ships_find_rammer(void);
int16_t ship_contains(int16_t x, int16_t y, uint16_t ship);
int16_t close_shot_hits(uint16_t target);
uint16_t ships_keep_in_sea(void);
uint16_t ship_escapes(uint16_t ship, uint16_t axis, int16_t correction);
int16_t ship_correction_y(int16_t ship);
int16_t ship_correction_x(int16_t ship);
Rect ship_hull_on_screen(uint16_t ship);
Rect ship_outline(uint16_t ship);

/* navalboa.c */
void ships_fight(uint8_t roman_fleet, uint8_t enemy_fleet, uint16_t attackers);
void ships_separate(uint16_t sunk);

/* navaldia.c */
void naval_report_show(uint16_t sunk, uint16_t escapes, uint16_t result);
uint8_t flagship_choose(uint8_t fleet);

/* navaldra.c */
void ship_draw(uint16_t ship);
void ships_draw(void);
uint16_t ship_lower_ramp(uint16_t ship);
void naval_draw_status(void);
void missiles_draw(uint16_t ship);
void ship_burn(uint16_t ship);
void shark_draw(uint16_t shark);
void naval_draw_totals(uint8_t roman_fleet, uint8_t enemy_fleet);

/* navalloa.c */
int16_t naval_battle_open(void);
int16_t naval_files_load(void);
void naval_opening_show(void);
void naval_pictures_free(void);
void naval_sounds_free(void);

/* navallos.c */
uint16_t boarding_losses(uint16_t ship, uint8_t percent);
void close_shot_fly(uint16_t ship);
void long_shot_fly(uint16_t ship);
uint16_t ships_ram(void);
int16_t naval_battle_round(uint8_t roman_fleet, uint8_t enemy_fleet);
void roman_fleet_lose_ships(uint8_t fleet);
void enemy_fleet_lose_ships(uint8_t fleet);

/* navalrun.c */
int16_t foreign_fleets_fight(uint8_t sea_zone, uint8_t roman_fleet);
uint16_t naval_battle_run(uint8_t roman_fleet, uint8_t enemy_fleet);

/* navalsce.c */
void naval_scene_draw(uint8_t roman_fleet, uint8_t enemy_fleet);
void water_colors_set(void);
void water_colors_move(void);

/* navalsin.c */
void flagships_sink(uint16_t sunk);

/* palace.c */
void palace_play(void);
void palace_move_guard(uint16_t step);
void palace_lightning(void);

/* pictures.c */
int16_t picture_load(char *name, Archive *archive, Sprite *sprite);
int16_t background_load(uint16_t number, Archive *archive);
int16_t read_background(uint16_t number, Archive *archive);
Sprite *sprites_load(char *name, Archive *archive, uint8_t colors[16]);
int16_t sprites_count(ArchiveItem *headers, Sprite *sprites);
int16_t load_pixels(ArchiveItem *pixels, Archive *archive, ArchiveItem *headers, Sprite *sprites, uint8_t colors[16]);
void sprites_free(Sprite *sprites);

/* province.c */
void province_list_show(void);
void province_orders_give(uint8_t province);
void foreign_area_show(uint8_t area);
void rome_orders_give(void);
void tribute_choose(uint8_t province);
void tribute_policy_choose(void);

/* racecere.c */
void ceremony_load(void);
void ceremony_play_arrival(void);
void ceremony_play_victory(uint8_t triumph);
void ceremony_free(void);

/* racedraw.c */
void track_marks_draw(int16_t moving);
void ceremony_draw_chariot(int16_t picture, int16_t x, int16_t step);
void ceremony_draw_flame(void);
void race_draw_driver(uint16_t chariot);
void race_draw_laps(void);
void race_draw_status(uint16_t all_shown);
void race_draw_speed(void);
void race_draw_speed_mark(void);
void race_draw_stamina(void);
void race_draw_wheels(void);
void track_draw(void);

/* racemenu.c */
void race_cheat(void);
void race_bet_choose(void);
void player_chariot_steer(void);

/* racerun.c */
int16_t race_sprites_load(void);
void race_sprites_free(void);
int16_t race_prepare(void);
void race_cancel(Sprite *picture);
void race_result_show(void);
void track_map_make(void);
void chariot_race_run(void);

/* racestep.c */
void race_step(void);
void wreck_move(uint16_t chariot);

/* racewrec.c */
void medics_play(void);

/* save.c */
void game_start_over(void);
uint16_t save_gather(void);
uint16_t save_scatter(void);
uint16_t save_files_find(char *pattern);
void save_slots_describe(int16_t last);

/* savedial.c */
void game_save(void);
void game_load(void);
void save_file_load(char *name);
uint16_t save_slot_choose(void);
uint16_t save_edit_description(uint16_t slot);
uint16_t save_game_choose(void);
void autosave_write(void);
bool autosave_find(char description[49]);
void autosave_load(void);
void disk_message_show(char *text);

/* screen.c */
void screen_save_scene(void);
void draw_to_hidden_screen(void);
void draw_to_visible_screen(void);
uint8_t screen_flip_end(void);
uint8_t screen_flip(void);
void screen_save_area(int16_t left, int16_t top, int16_t right, int16_t bottom);
void screen_show_area(int16_t left, int16_t top, int16_t right, int16_t bottom);

/* sound.c */
void sound_stop(void);
void sound_play(uint8_t number);
void sound_load(uint8_t number);
void sound_free(uint8_t number);
void sound_driver_load(void);
uint8_t *load_file(uint16_t number);

/* spritetr.c */
void sprite_tree_draw(SpriteNode *node, int16_t x, int16_t y);

/* startup.c */
void graphics_start(void);
void options_read(int16_t count, char *words[]);
int16_t game_prepare(void);
void hidden_screen_reserve(void);

/* statusvi.c */
void difficulty_levels_draw(void);
void player_status_draw(void);
void player_talents_draw(uint16_t talents);
void province_manpower_draw(uint16_t manpower);
void province_draw_row(uint16_t province, int16_t y);
void province_status_draw(uint16_t province);
void view_draw_edge(void);

/* story.c */
void story_skip_lines(uint16_t count);
void story_print(char *text, uint16_t color, char quote);
void story_wait(void);

/* talks.c */
int16_t talks_show(uint8_t province, ArchiveItem *texts);
void scout_report_show(uint8_t province, Archive *archive);

/* talkscou.c */
int16_t talks_hold(uint8_t province, uint8_t legion);

/* text.c */
int16_t text_edit(char *text, Point *place, int16_t max_length, int16_t max_width);
char *text_pick_variant(char *text);
char *roman_numeral(uint16_t number);
void text_draw(char *text, int16_t x, int16_t y);
void text_draw_number(int32_t number, int16_t x, int16_t y);
void text_draw_number_right(int32_t number, int16_t right, int16_t y);
void text_draw_number_on_field(int32_t value, int16_t x, int16_t y, int16_t width);
void text_draw_number_right_on_field(int32_t value, int16_t x, int16_t y, int16_t width);
void text_draw_on_field(char *text, int16_t x, int16_t y, int16_t width);
void text_draw_centered_on_field(char *text, int16_t x, int16_t y);
void text_draw_centered(char *text, int16_t x, int16_t y);
void text_draw_right(char *text, int16_t right, int16_t y);
int16_t text_width(char *text);
Rect text_box(char *text, int16_t min_width, int16_t extra_lines, int16_t x, int16_t y);

/* title.c */
void title_show(void);
int16_t title_key_poll(void);
void title_water_set(void);
void title_water_move(void);
int16_t title_credits_show(void);
void credits_show(void);
int16_t credit_show(Credit *credit, uint16_t ticks);

/* turn.c */
void turn_end(void);
void province_check_rebellion(uint16_t province);
void foreign_forces_act(void);

/* wait.c */
uint8_t click_wait(void);
void click_end(void);
void confirm_wait(void);
uint8_t key_poll_as_mouse(void);

/* world.c */
uint8_t province_sea_zone(uint8_t province);
uint16_t province_mood(uint16_t province);
void rank_update(void);
void prestige_change(int16_t change);

#endif
