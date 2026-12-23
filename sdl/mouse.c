/* The mouse driver. */
#include "pc.h"

enum { BUTTONS = 2 };

struct clicks {                                 /* what the driver counts until somebody asks */
    uint16_t count;
    Point where;                                /* the last one */
};

static float exact_x = SCREEN_COLUMNS / 2, exact_y = SCREEN_ROWS / 2;       /* in columns and rows of the screen */
static Point place;                             /* the same in whole ones, which is all that the game knows */
static int16_t first_column, last_column = SCREEN_COLUMNS - 1, first_row, last_row = SCREEN_ROWS - 1;
static uint16_t held;                           /* one bit for each button */
static uint16_t unseen, let_go;                 /* the same: the game has not looked since it was pressed; and since then */
static uint64_t pressed_at;                     /* it was let go again. The time is in milliseconds. */
static struct clicks presses[BUTTONS], releases[BUTTONS];

static void go_to(float x, float y)
{
    const float ALMOST_ONE = 0.99f;

    exact_x = SDL_clamp(x, (float)first_column, (float)last_column + ALMOST_ONE);
    exact_y = SDL_clamp(y, (float)first_row, (float)last_row + ALMOST_ONE);
    place = (Point){ (int16_t)SDL_floorf(exact_x), (int16_t)SDL_floorf(exact_y) };
}

/* ---- What the player does */

void mouse_moved(float x, float y)
{
    go_to(x, y);
}

/* For a mouse that has another speed than in Windows */
void mouse_moved_by(float x, float y)
{
    go_to(exact_x + x, exact_y + y);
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

/* ---- The smooth cursor. As long as the game puts its cursor where it was told that the mouse is, the smooth one is where the
 * mouse is now. That stays so if the game hides its cursor for a while, and shows it again at the old place before it looks where
 * the mouse is. But the game can also put it somewhere else, for example with the keys. */

static Point told = { -1, -1 }, cursor = { -1, -1 };       /* -1 = not yet */
static bool follows = true;

bool cursor_is_smooth(int16_t x, int16_t y)
{
    bool same_place = cursor.x < 0 || (x == cursor.x && y == cursor.y);

    follows = (x == told.x && y == told.y) || (same_place && follows && told.x >= 0);
    cursor = (Point){ x, y };
    return settings.smooth_cursor;
}

void mouse_cursor_place(float *x, float *y)
{
    *x = follows ? exact_x : (float)cursor.x + 0.5f;
    *y = follows ? exact_y : (float)cursor.y + 0.5f;
}

/* ---- What the game asks for */

/* If the pointer had to go somewhere else, the mouse of the PC goes with it. */
static void set(int x, int y)
{
    go_to((float)x + 0.5f, (float)y + 0.5f);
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
    *position = told = place;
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
    *position = told = clicks->where;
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

    go_to(exact_x, exact_y);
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
