#ifndef PC_H
#define PC_H

#include "../machine.h"

#include <SDL3/SDL.h>

/* A PC for the game, made with SDL3. Everything happens in one thread: the game runs, and whenever it waits, it calls
 * let_time_pass (clock.c). That does what the hardware of a PC would have done meanwhile. */
enum { SCREEN_COLUMNS = 320, SCREEN_ROWS = 200 };

#define TITLE "Centurion: Defender of Rome"

/* settings.c - what the player has chosen. It stays in centurion.ini, beside the program. */
enum { GRAPHICS_VGA, GRAPHICS_EGA, GRAPHICS_TANDY, GRAPHICS_KINDS };
enum { SOUND_ADLIB, SOUND_ROLAND, SOUND_TANDY, SOUND_SPEAKER, SOUND_KINDS };
enum { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_LEFT_CLICK, KEY_RIGHT_CLICK, KEY_SOUND, KEYS_OF_GAME,        /* the game has these */
       KEY_BORDERLESS = KEYS_OF_GAME, KEY_SETTINGS, KEYS };
enum { MOVES = 19, NO_KEY = -1 };
enum { SPEED_NORMAL = 100, SPEED_LEAST = 20, SPEED_MOST = 200 };          /* of the mouse */
enum { GAME_SPEED_NORMAL = 100, GAME_SPEEDS = 10 };
extern const int game_speeds[GAME_SPEEDS];

typedef struct {
    SDL_Scancode key;
    bool ctrl;                          /* only together with Ctrl */
} Shortcut;

typedef struct {
    int graphics, sound;                /* from the next start on */
    int volume, mouse_speed, game_speed;        /* percent */
    bool borderless, skip_question, autosave, fix_bugs, smooth_cursor, help_texts, smoother_animations, improved_ai;
    Shortcut keys[KEYS];
    Shortcut moves[MOVES];              /* SDL_SCANCODE_UNKNOWN = none of its own, but what `keys` has for it */
    char folder[2048];                  /* the player's copy of the game; "" if nothing was chosen */
} Settings;

extern Settings settings;
extern const Settings settings_default;
void settings_load(void);
void settings_save(void);
char **settings_words(int *count, char *words[]);       /* the words behind the name of the program, with the settings first */
void shortcut_name(Shortcut shortcut, char *name, size_t size);

/* moves.c - the keys in fights */
typedef struct {
    Fight fight;
    const char *label, *name;           /* for the player, and in centurion.ini */
    int key, with;                      /* what the game knows it by: one of `keys` or two at the same time; NO_KEY = none */
} Move;
extern const Move moves[MOVES];
bool shortcut_is(Shortcut one, Shortcut other);
Shortcut move_usual_key(const Settings *of, int move);  /* without one of its own; SDL_SCANCODE_UNKNOWN if it takes two */
Shortcut move_key(const Settings *of, int move);
void move_name(const Settings *of, int move, char *name, size_t size);
int move_find(const SDL_KeyboardEvent *event);  /* in the fight that is going on; -1 = none */
SDL_Scancode move_told(int move);       /* the keys that the game wants for it */
SDL_Scancode move_told_with(int move);
bool move_has_moved(const SDL_KeyboardEvent *event, int action);        /* whether this was a move that has another key now */

/* tabs.c - the window for the settings. While it is open, the game waits. */
extern bool tabs_open;
void tabs_run(SDL_Window *window, SDL_Renderer *renderer);
void tabs_draw(void);

/* display.c - the picture on the monitor, as 0x00RRGGBB. Returns whether it is another one than the last time. */
bool monitor_picture(const uint32_t **picture);
void display_tick(uint32_t ticks);      /* so many ticks are over */

/* The cursor of the game in the colors that the monitor shows, as 0xAARRGGBB, with one empty pixel around it. Returns
 * false if it is too large. */
enum { CURSOR_ROOM = 34 };
bool monitor_cursor(uint32_t pixels[CURSOR_ROOM][CURSOR_ROOM]);
struct Sprite;
uint32_t *monitor_sprite(const struct Sprite *sprite, int *wide, int *high);    /* the same for any sprite; for SDL_free */

/* glide.c - the units of a land battle, while they glide. `seen` is the place of the screen, and `shade` is 0xFF for all their light. */
bool glide_draw(SDL_Renderer *renderer, const SDL_FRect *seen, uint8_t shade);
void glide_forget(void);                /* the textures are gone */

/* keyboard.c, mouse.c */
void keyboard_event(const SDL_KeyboardEvent *event);
extern bool keyboard_is_for_text;
void mouse_moved_by(float x, float y);
void mouse_let_go(void);
void mouse_cursor_place(float *x, float *y);    /* where the smooth cursor points to */

/* shortcuts.c - what a key does with the settings of the player. Returns KEY_BORDERLESS or KEY_SETTINGS if it is for the
 * program; the game gets all others. */
int shortcut_event(SDL_KeyboardEvent event);
void shortcuts_let_go(void);            /* the game does not hear any more what happens to the keys that are down */

void mouse_moved(float x, float y);     /* in columns and rows of the screen */
void mouse_button_event(uint8_t button, bool down);

/* disk.c */
bool disk_can_write(void);
const char *disk_home(void);            /* the folder of the program; its name ends with \ */
const char *disk_saves(void);           /* the folder saves in it, the same way */
void disk_use_copy(const char *folder); /* where the files of the game are from now on */
const char *disk_copy(void);
bool disk_has(const char *name);        /* whether this file is there */

/* find.c */
bool copy_find(int *count, char ***words);      /* the player's copy of the game; false if the player gives up. This adds
                                         * the settings to the words. */
char *folder_choose(SDL_Window *window);        /* for SDL_free; NULL if the player has chosen none */
bool folder_may_be_good(const char *folder);    /* the game or images of floppy disks are in it */
bool copy_has_graphics(int graphics);

/* instance.c. If the game is running already, this shows its window and returns false. */
bool instance_is_first(void);

/* ask.c - the window that asks for it. `problem` says what is wrong, and in the next line where; NULL = nothing yet. */
enum { ANSWER_QUIT, ANSWER_BROWSE };
extern SDL_Window *ask_window;          /* NULL if it is closed */
int ask_player(const char *problem);
void ask_close(void);

/* font.c. Without a renderer, font_letter only measures. */
int font_letter(SDL_Renderer *renderer, const char **text, float x, float y);
int font_width(const char *text);
void font_draw(SDL_Renderer *renderer, const char *text, float x, float y);

/* floppy.c */
extern const char *const game_files[];
extern const int game_file_count;
const char *floppy_copy(const char *image, const char *folder);

/* midi.c */
extern SDL_Mutex *midi_lock;            /* NULL if no MIDI output is in use */
void midi_close(void);
void midi_volume(int percent);

/* soundcard.c */
void sound_volume(int percent);

/* window.c */
bool window_open(void);
void window_handle_events(void);
void window_show_picture(bool again);   /* `again` = even if it has not changed */
bool window_show_cursor(void);          /* only the smooth cursor; false if it has not moved */
uint64_t window_cursor_time(void);      /* how many nanoseconds there should be between two such calls */
void window_draw_behind(int wide, int high);    /* the picture of the game, darker, behind something else */
void window_rebuild(void);              /* the graphics card has lost everything */
void window_use_settings(void);
void window_show_message(const char *text);
void window_move_mouse(int x, int y);
void window_place(int x, int y, float *window_x, float *window_y);     /* where a pixel of the screen is */

#endif
