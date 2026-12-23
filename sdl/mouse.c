/* The mouse driver. */
#include "pc.h"

enum { BUTTONS = 2 };

struct clicks {                                 /* what the driver counts until somebody asks */
    uint16_t count;
    Point where;                                /* the last one */
};

static Point place;
static int16_t first_column, last_column = SCREEN_COLUMNS - 1, first_row, last_row = SCREEN_ROWS - 1;
static uint16_t held;                           /* one bit for each button */
static uint16_t unseen, let_go;                 /* the same: the game has not looked since it was pressed; and since then */
static uint64_t pressed_at;                     /* it was let go again. The time is in milliseconds. */
static struct clicks presses[BUTTONS], releases[BUTTONS];

static void go_to(int x, int y)
{
    place.x = (int16_t)SDL_clamp(x, first_column, last_column);
    place.y = (int16_t)SDL_clamp(y, first_row, last_row);
}

/* ---- What the player does */

void mouse_moved(float x, float y)
{
    go_to((int)SDL_floorf(x), (int)SDL_floorf(y));
}

/* For a mouse that has another speed than in Windows. What is less than a pixel counts the next time. */
void mouse_moved_by(float x, float y)
{
    static float rest_x, rest_y;
    float new_x = (float)place.x + rest_x + x, new_y = (float)place.y + rest_y + y;

    go_to((int)SDL_floorf(new_x), (int)SDL_floorf(new_y));
    rest_x = place.x == (int)SDL_floorf(new_x) ? new_x - SDL_floorf(new_x) : 0;
    rest_y = place.y == (int)SDL_floorf(new_y) ? new_y - SDL_floorf(new_y) : 0;
}

void mouse_let_go(void)
{
    held = let_go = unseen = 0;
}

void mouse_button_event(uint8_t button, bool down)
{
    int number = button == SDL_BUTTON_LEFT ? 0 : 1;
    uint16_t bit = (uint16_t)(1 << number);
    struct clicks *clicks = down ? &presses[number] : &releases[number];

    if (button != SDL_BUTTON_LEFT && button != SDL_BUTTON_RIGHT)
        return;
    if (down) {
        held |= bit;
        unseen |= bit;
        let_go &= ~bit;
        pressed_at = SDL_GetTicks();
    } else if (unseen & bit)
        let_go |= bit;
    else
        held &= ~bit;
    clicks->count++;
    clicks->where = place;
}

/* ---- What the game asks for */

/* If the pointer had to go somewhere else, the mouse of the PC goes with it. */
static void set(int x, int y)
{
    go_to(x, y);
    window_move_mouse(place.x, place.y);
}

bool mouse_driver_reset(void)
{
    first_column = first_row = 0;
    last_column = SCREEN_COLUMNS - 1;
    last_row = SCREEN_ROWS - 1;
    SDL_zeroa(presses);
    SDL_zeroa(releases);
    set(SCREEN_COLUMNS / 2, SCREEN_ROWS / 2);
    return true;
}

/* The game mostly looks whether a button is down right now, which was often enough on a slow PC. A quick tap is over
 * before the next look, so the button stays down until then. But if the game was busy for a while, it misses the tap, as
 * it always did. */
uint16_t mouse_driver_read(Point *position)
{
    enum { MILLISECONDS_KEPT = 100 };
    uint16_t answer;

    let_time_pass();
    if (SDL_GetTicks() - pressed_at > MILLISECONDS_KEPT) {
        held &= ~let_go;
        let_go = 0;
    }
    answer = held;
    held &= ~let_go;
    let_go = unseen = 0;
    *position = place;
    return answer;
}

void mouse_driver_move(int16_t x, int16_t y)
{
    let_time_pass();                            /* what the mouse did before does not count any more */
    set(x, y);
}

static uint16_t take(struct clicks *all, uint16_t button, uint16_t *count, Point *position)
{
    struct clicks *clicks = &all[button % BUTTONS];

    let_time_pass();
    *count = clicks->count;
    *position = clicks->where;
    clicks->count = 0;
    return held;
}

uint16_t mouse_driver_presses(uint16_t button, uint16_t *count, Point *position)
{
    return take(presses, button, count, position);
}

uint16_t mouse_driver_releases(uint16_t button, uint16_t *count, Point *position)
{
    return take(releases, button, count, position);
}

static void keep_inside(void)
{
    Point before = place;

    go_to(place.x, place.y);
    if (place.x != before.x || place.y != before.y)
        window_move_mouse(place.x, place.y);
}

void mouse_driver_columns(int16_t left, int16_t right)
{
    first_column = left;
    last_column = right;
    keep_inside();
}

void mouse_driver_rows(int16_t top, int16_t bottom)
{
    first_row = top;
    last_row = bottom;
    keep_inside();
}
