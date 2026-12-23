#ifndef PC_H
#define PC_H

#include "../machine.h"

#include <SDL3/SDL.h>

/* A PC for the game, made with SDL3. Everything happens in one thread: the game runs, and whenever it waits, it calls
 * let_time_pass (clock.c). That does what the hardware of a PC would have done meanwhile. */
enum { SCREEN_COLUMNS = 320, SCREEN_ROWS = 200 };

#define TITLE "Centurion: Defender of Rome"

/* display.c - the picture on the monitor, as 0x00RRGGBB. Returns whether it is another one than the last time. */
bool monitor_picture(const uint32_t **picture);

/* keyboard.c, mouse.c */
void keyboard_event(const SDL_KeyboardEvent *event);
void mouse_moved(float x, float y);     /* in columns and rows of the screen */
void mouse_button_event(uint8_t button, bool down);

/* disk.c */
const char *disk_home(void);            /* the folder for what the program writes; its name ends with \ */
void disk_use_copy(const char *folder); /* where the files of the game are from now on */
bool disk_has(const char *name);        /* whether this file is there */

/* find.c */
bool copy_find(int count, char *words[]);       /* the player's copy of the game; false if the player gives up */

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

/* window.c */
bool window_open(void);
void window_handle_events(void);
void window_show_picture(bool again);   /* `again` = even if it has not changed */
void window_show_message(const char *text);
void window_move_mouse(int x, int y);
void window_place(int x, int y, float *window_x, float *window_y);     /* where a pixel of the screen is */

#endif
