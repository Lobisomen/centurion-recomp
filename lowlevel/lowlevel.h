/* What was written in assembly language in the original. Each file here belongs to the one of the same name in
 * src/asm of centurion-decomp. game.h includes this, after the records of the game. */
#ifndef LOWLEVEL_H
#define LOWLEVEL_H

typedef void (*PointVisitor)(int16_t x, int16_t y);

/* ---- The data segment of the original program, from the player's copy (data.c) */
struct place {
    void *variable;
    size_t size;                        /* of one of its parts here */
    uint16_t at;                        /* its address in the original */
    uint16_t count;                     /* of its parts */
    const char *part;                   /* what is in a part: b, h, w = 8, 16, 32 bits; p, f = near and far
                                         * pointer; t = pointer to a text, an empty one if it is 0 in the original;
                                         * m = pointer to the items of a menu */
};
extern const struct place places[];
extern const uint16_t place_count;
bool data_load(void);                   /* false if it is missing or not the right version */
bool version_is_right(const uint8_t *file, size_t size);
char *text_at(uint16_t address);        /* a text, or something else that is only bytes. Some variables, and also
                                         * saved games, have such addresses in place of pointers */

/* ---- Memory (memory.c). In units of 16 bytes; all bytes are 0 at first. */
uint8_t *large_block_reserve(uint16_t units);   /* NULL if there is none left */
void large_block_free(const uint8_t *inside);   /* any place inside of the block */
size_t large_block_rest(const uint8_t *inside); /* how much there is from this place to the end of its block */

/* ---- Time (timer.c) */
void timer_interrupt(uint32_t ticks);
void timer_start(uint16_t timer);
void timer0_start(void);
void timer_start_all(void);
void timer0_wait(uint16_t ticks);
void pause_wait(uint16_t ticks);
uint16_t timer_elapsed(uint16_t timer);
uint16_t timer0_elapsed(void);

/* ---- Keyboard and mouse (keyboard.c, mouse.c) */
uint8_t key_poll(void);
void keys_clear(void);
void keyboard_interrupt(uint8_t code, uint8_t shift);
int16_t mouse_reset(void);
void mouse_poll(void);
void mouse_move_to(uint16_t x, int16_t y);
void mouse_poll_presses(uint16_t button);
void mouse_limit_x(int16_t left, int16_t right);
void mouse_limit_y(int16_t top, int16_t bottom);

/* ---- Sound (sound.c) */
void sound_start(const uint8_t *sound);
void sound_silence(void);

/* ---- Numbers and shapes (helpers.c, random.c, circles.c, rect.c) */
int16_t add_capped(int16_t value, int16_t amount, int16_t maximum);
int16_t subtract_floored(int16_t value, int16_t amount, int16_t minimum);
int16_t same_sign(int16_t a, int16_t b);
void text_table_copy(char *to, uint16_t index, const ArchiveItem *table);
void clock_read(void);
uint16_t random_below(uint16_t limit);
int16_t circle_contains(int16_t x, int16_t y, const Circle *circle);
int16_t circles_touch(const Circle *a, const Circle *b);
int16_t rect_intersect(const Rect *a, const Rect *b, Rect *common);
void rect_union(const Rect *a, const Rect *b, Rect *both);
int16_t rect_contains(int16_t x, int16_t y, const Rect *rect);

/* ---- Unpacking (lzss.c) */
void lzss_unpack(int16_t file, uint8_t *to, uint16_t packed_size);

/* ---- Drawing. draw_target says where to, and draw_color has the color; with 0x40 in its upper half, the
 * color is combined with what is there, so that drawing twice changes nothing. */
void show_visible_screen(void);
void draw_pixel(int16_t x, int16_t y);
uint16_t pixel_color(int16_t x, int16_t y);
void draw_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void draw_filled(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void draw_horizontal(int16_t x1, int16_t y, int16_t x2);
void draw_square(int16_t x, int16_t y);
void draw_pixel_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void line_walk(int16_t x1, int16_t y1, int16_t x2, int16_t y2, PointVisitor visit);
void circle_walk(int16_t x, int16_t y, int16_t radius, PointVisitor visit);
void track_mark_draw(int16_t x, int16_t y, uint16_t looks);
void text_draw_letter(uint8_t letter, int16_t x, int16_t y);
void sprite_draw(const Sprite *sprite, int16_t x, int16_t y);

/* ---- Pictures and screens (colors.c, picture.c, copyarea.c) */
void color_set(int16_t color, int16_t red, int16_t green, int16_t blue);
void colors_load(const uint8_t *colors);
void picture_to_planes(Sprite *picture, const uint8_t *from);
void sprite_remap_colors(const uint8_t colors[16], Sprite *sprite);
void picture_free(const Sprite *sprite);
void picture_expand(const Sprite *from, Surface *to);
void picture_planes_copy(const Sprite *from, Surface *to);
void surface_grab(const DrawTarget *from, const Point *position, const Surface *surface);
void surface_draw(const DrawTarget *to, const Point *position, const Surface *surface);
void screen_copy(const uint8_t *from, uint8_t *to);
void screen_copy_area(const DrawTarget *from, const DrawTarget *to, const Rect *area, int16_t x, int16_t y);
void copy_tandy_page(uint8_t from, uint8_t to, const Rect *area);

#endif
