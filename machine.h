/* The PC that the game was written for: what the original asked of the BIOS, DOS, the mouse driver and the display
 * card, by interrupts and ports. Functions that src/asm already had for this keep their names. The folder `sdl` has
 * them for the PCs of today. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int16_t x, y;
} Point;

/* ---- Interrupts 8 and 9. They came whenever the timer ticked or a key moved, whatever the program was doing. Here,
 * they only come while this function runs. So whoever waits for time, a key or the mouse has to call it. */
void let_time_pass(void);
void timer_install(void);               /* the ticks begin */
void timer_restore(void);

enum { TIMER_CLOCK = 1193182, TIMER_TICK = 0x3FFF };    /* its counts in a second, and how many of them make a tick */

/* ---- The display card. display_kind (and graphics_display) says which one:
 *   2, 8   VGA: one byte for each pixel
 *   4      EGA: a place is 8 pixels. It has a byte in each of four planes, which hold one bit of the color each.
 *   6      Tandy: two pixels in a byte. Rows 0, 4, 8 ... come first, 0x2000 bytes later rows 1, 5, 9 ... */
void display_detect(void);
void text_mode_show(void);
uint8_t *graphics_mode_show(void);      /* the mode that belongs to graphics_display; returns its first pixel */
void retrace_wait(void);                /* until the monitor begins with its next picture */

void vga_color(uint8_t number, uint8_t red, uint8_t green, uint8_t blue);      /* 0 to 63 each */
void vga_colors(const uint8_t *table);  /* all 256, three bytes for each */

uint8_t ega_read(const uint8_t *place, int plane);
void ega_write(uint8_t *place, int plane, uint8_t byte);
void ega_screen_show(const uint8_t *place);     /* the picture on the monitor begins here */

int16_t tandy_pages_reserve(void);      /* 0 = done */
void tandy_page_register(uint8_t value);        /* port 3DF: bits 0-2 = page on the monitor, bits 3-5 = page to draw on */

/* ---- The keyboard: interrupt 16 */
bool bios_key(uint8_t *character, uint8_t *number);     /* the next key; false if there is none */

/* ---- Not in the original: for the settings of the port */
void keyboard_for_text(bool on);        /* whether the player types a text now, so that every key is what is printed on it */
typedef enum { FIGHT_NONE, FIGHT_ARENA, FIGHT_RACE, FIGHT_NAVAL, FIGHTS } Fight;
void keys_for_fight(Fight fight);        /* the player can choose other keys for each kind of fight; see sdl/moves.c */
bool autosave_is_on(void);              /* whether the game is saved every turn */
bool file_replace(const char *name, const void *content, uint16_t size);     /* the old file stays if that fails */
bool cursor_is_smooth(int16_t x, int16_t y);     /* the cursor goes there. Whether the window draws it, and not the game */
bool bugs_are_fixed(void);               /* whether the player wants the game without the mistakes that the original has */
bool ai_is_improved(void);               /* whether charging units go around their own men; see game/wayround.c */
bool looks_are_fixed(void);             /* the same for mistakes that only change what the player sees: always here, but not when
                                         * the game is compared with the original */
uint16_t player_ticks(uint16_t ticks);  /* how many ticks take as long now as these do at the usual speed of the game: for
                                         * what follows the player's hand or the music, and not the game */
bool help_is_on(void);                  /* whether the player wants to see the boxes of game/help.c */
float tick_part(void);                  /* how much of the next tick is over, from 0 to 1 */
bool animations_are_smooth(void);        /* whether the player wants them smoother than in the original; see game/sea.c and game/glide.c */
void vga_colors_turn(uint8_t first, uint8_t count, uint16_t ticks);     /* from now on, every color takes the one before it when
                                         * so many ticks are over, and the first one the last; 0 = they stay as they are */
void display_keep(void);                /* remember what is on the display card, and */
void display_restore(void);             /* go back to that */
bool question_is_skipped(void);         /* whether the player wants to do without the question from the manual */

/* ---- The mouse driver: interrupt 33, functions 0 and 3 to 8. Those that return a number give the buttons which are
 * down: 1 = left, 2 = right. */
bool mouse_driver_reset(void);          /* false if there is no mouse */
uint16_t mouse_driver_read(Point *position);
void mouse_driver_move(int16_t x, int16_t y);
uint16_t mouse_driver_presses(uint16_t button, uint16_t *count, Point *position);      /* since the last call, and */
uint16_t mouse_driver_releases(uint16_t button, uint16_t *count, Point *position);     /* where the last one was */
void mouse_driver_columns(int16_t left, int16_t right);
void mouse_driver_rows(int16_t top, int16_t bottom);

/* ---- Sound. The game calls its sound driver (folder `drivers`), and the driver writes to the ports of the loudspeaker or
 * of the sound card (folder `chips`). */
int16_t adlib_detect(void);
bool sound_driver_use(uint16_t number, const uint8_t *file, size_t size);       /* false if it cannot play here */
void sound_driver_start(const uint8_t *sound, size_t size);
void sound_driver_stop(void);
void sound_driver_switch(bool on);
void sound_driver_tick(void);           /* comes 72.8 times a second, whatever the game is doing: from another thread */

bool sound_card_open(void);             /* the ticks begin; false if this PC has nothing that can play */
bool midi_open(void);                   /* the same for the Roland */
void sound_card_lock(void);             /* no tick comes until sound_card_unlock */
void sound_card_unlock(void);
uint8_t port_read(uint16_t port);
void port_write(uint16_t port, uint8_t value);
void midi_wait(int ticks);              /* what goes to the Roland after this has to wait */

/* ---- DOS: interrupt 21, and the clock and the list of parts from the BIOS (1A and 11). The functions for files
 * return 0, or the number of an error. */
void text_print(const char *text, int16_t length);
_Noreturn void program_exit(int16_t code);
void bios_clock(uint16_t ticks[2]);     /* since midnight; the upper half comes first */
void drive_select(uint8_t drive);       /* 0 = A */
int16_t drive_current(void);
int16_t floppy_drives_count(void);

enum { DOS_NAME_SIZE = 13 };
typedef struct {
    uint32_t size;
    char name[DOS_NAME_SIZE];
} FoundFile;

uint16_t dos_find_first(const char *pattern, FoundFile *found);
uint16_t dos_find_next(FoundFile *found);
uint16_t dos_open(const char *name, int16_t *file);
uint16_t dos_create(const char *name, int16_t *file);
uint16_t dos_read(int16_t file, void *to, uint16_t size, uint16_t *done);
uint16_t dos_write(int16_t file, const void *from, uint16_t size, uint16_t *done);
void dos_seek(int16_t file, uint32_t place);
uint16_t dos_close(int16_t file);

#endif
