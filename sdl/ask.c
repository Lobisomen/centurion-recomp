/* The window that asks for the player's copy of the game. It looks like the boxes in the game, but its pictures and
 * letters are our own, because those of the game are still to be found. */
#include "pc.h"

#include <string.h>

static const uint8_t officer_png[] = {
#embed "../icon/officer.png"
};
static const uint8_t title_png[] = {
#embed "../icon/title.png"
};

/* All places are counted in points as large as those of the game. */
enum { WIDE = 336, HIGH = 206, OFFICER = 64 };
enum { TEXT_LEFT = 20, TEXT_TOP = 97, TEXT_WIDTH = WIDE - 2 * TEXT_LEFT, LINE = 11 };
enum { BUTTONS = 2, BUTTON_TOP = 174, BUTTON_HIGH = 17, BUTTON_EDGE = 8, BUTTON_GAP = 7 };
enum { BLACK = 0x000000, DARK = 0x555555, GRAY = 0xAAAAAA, WHITE = 0xFFFFFF, RED = 0x8B1A1A, LIGHT_RED = 0xD05050 };

SDL_Window *ask_window;
static SDL_Renderer *renderer;
static SDL_Texture *officer, *title;

static const char *const names[BUTTONS] = { "Choose folder...", "Quit" };
static const int answers[BUTTONS] = { ANSWER_BROWSE, ANSWER_QUIT };

/* ---- Drawing */

static void set_color(uint32_t color)
{
    SDL_SetRenderDrawColor(renderer, (uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color, SDL_ALPHA_OPAQUE);
}

static void fill(int x, int y, int wide, int high, uint32_t color)
{
    set_color(color);
    SDL_RenderFillRect(renderer, &(SDL_FRect){ (float)x, (float)y, (float)wide, (float)high });
}

static void draw_picture(SDL_Texture *picture, int x, int y, int wide, int high)
{
    SDL_RenderTexture(renderer, picture, NULL, &(SDL_FRect){ (float)x, (float)y, (float)wide, (float)high });
}

/* In several lines, broken between words, or anywhere, as names of folders need it. Returns where the next line is. */
static int draw_lines(const char *text, int y, uint32_t color, bool anywhere)
{
    set_color(color);
    while (*text) {
        const char *end = text, *next = text;
        int width = -1;
        char line[200];

        while (*next && (width += font_letter(NULL, &next, 0, 0)) <= TEXT_WIDTH)
            if (anywhere || !*next || *next == ' ')
                end = next;
        if (end == text)                        /* a word that is too long for one line */
            end = next;
        SDL_strlcpy(line, text, SDL_min(sizeof line, (size_t)(end - text) + 1));
        font_draw(renderer, line, TEXT_LEFT, (float)y);
        y += LINE;
        text = end + (!anywhere && *end == ' ');
    }
    return y;
}

/* The name of a folder has room for two lines. If it is longer, its middle is left out. */
static int draw_place(const char *place, int y)
{
    enum { ROOM = 2 * TEXT_WIDTH - 20 };
    size_t size = SDL_strlen(place), half = size / 2;
    char *shorter = NULL;

    while (font_width(shorter ? shorter : place) > ROOM && half > 1) {
        const char *rest = place + size - --half;

        while (half > 1 && (place[half] & 0xC0) == 0x80)
            half--;
        while ((*rest & 0xC0) == 0x80)          /* not in the middle of a letter */
            rest++;
        SDL_free(shorter);
        if (SDL_asprintf(&shorter, "%.*s...%s", (int)half, place, rest) < 0)
            shorter = NULL;
    }
    y = draw_lines(shorter ? shorter : place, y, BLACK, true);
    SDL_free(shorter);
    return y;
}

static int button_left(int button)
{
    int left = TEXT_LEFT;

    for (int i = 0; i < button; i++)
        left += font_width(names[i]) + 2 * BUTTON_EDGE + BUTTON_GAP;
    return left;
}

static void draw_button(int button, bool chosen)
{
    int left = button_left(button), wide = font_width(names[button]) + 2 * BUTTON_EDGE;

    fill(left, BUTTON_TOP, wide, BUTTON_HIGH, BLACK);
    fill(left + 1, BUTTON_TOP + 1, wide - 2, BUTTON_HIGH - 2, chosen ? RED : DARK);
    fill(left + 1, BUTTON_TOP + 1, wide - 2, 1, chosen ? LIGHT_RED : WHITE);
    set_color(WHITE);
    font_draw(renderer, names[button], (float)(left + BUTTON_EDGE), BUTTON_TOP + 5);
}

/* The same lines as in draw_box of the game: white above, dark at the sides, black below, and corners cut at an angle */
static void draw_box(void)
{
    enum { EDGE = 6, ACROSS = WIDE - 2 * EDGE, DOWN = HIGH - 2 * EDGE };

    fill(0, 0, WIDE, HIGH, BLACK);
    fill(EDGE, EDGE, ACROSS, DOWN, GRAY);
    for (int i = 0; i < 2; i++) {
        fill(EDGE + i, EDGE + i, 1, DOWN - 2 * i, DARK);
        fill(EDGE + ACROSS - 1 - i, EDGE + i, 1, DOWN - 2 * i, DARK);
        fill(EDGE + i, EDGE + DOWN - 1 - i, ACROSS - 2 * i, 1, BLACK);
        fill(EDGE + i, EDGE + i, ACROSS - 2 * i, 1, WHITE);
    }
    fill(EDGE + 3, EDGE + 3, ACROSS - 6, DOWN - 6, DARK);
    fill(EDGE + 4, EDGE + 4, ACROSS - 8, DOWN - 8, GRAY);
}

/* `problem` is what is wrong, and in the next line where */
static void draw(const char *problem, int chosen)
{
    enum { PICTURE_TOP = 19, TITLE_LEFT = 97, TITLE_TOP = 14, NAME_LEFT = 168, NAME_TOP = 69 };
    const char *place = problem ? strchr(problem, '\n') : NULL;
    int y = TEXT_TOP;

    draw_box();
    fill(TEXT_LEFT, PICTURE_TOP, OFFICER + 4, OFFICER + 4, DARK);
    fill(TEXT_LEFT, PICTURE_TOP + OFFICER + 3, OFFICER + 4, 1, WHITE);
    fill(TEXT_LEFT + OFFICER + 3, PICTURE_TOP, 1, OFFICER + 4, WHITE);
    draw_picture(officer, TEXT_LEFT + 2, PICTURE_TOP + 2, OFFICER, OFFICER);
    draw_picture(title, TITLE_LEFT, TITLE_TOP, title->w / 2, title->h / 2);        /* its points are finer */
    for (int i = 1; i >= 0; i--) {
        set_color(i ? DARK : WHITE);
        font_draw(renderer, "D E F E N D E R   O F   R O M E", (float)(NAME_LEFT + i), (float)(NAME_TOP + i));
    }
    if (place) {
        char *what = SDL_strndup(problem, (size_t)(place - problem));

        y = draw_lines(what, y, RED, false);
        y = draw_place(place + 1, y) + 4;
        SDL_free(what);
        draw_lines("Please choose another folder. The game must be version 1.00B, dated 29 May 1990.",
                   y, BLACK, false);
    } else {
        y = draw_lines("To play, you need your own copy of the original DOS game (version 1.00B, dated 29 May 1990).", y, BLACK, false) + 4;
        draw_lines("Choose the folder with your game files or floppy disk images. Your files will not be changed.",
                   y, BLACK, false);
    }
    for (int i = 0; i < BUTTONS; i++)
        draw_button(i, i == chosen);
    SDL_RenderPresent(renderer);
}

/* ---- The window */

static SDL_Texture *load(const uint8_t *png, size_t size)
{
    SDL_Surface *picture = SDL_LoadPNG_IO(SDL_IOFromConstMem(png, size), true);
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, picture);

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
    SDL_DestroySurface(picture);
    return texture;
}

static bool open_window(void)
{
    SDL_Rect room = { 0, 0, 2 * WIDE, 2 * HIGH };
    int fits, times;

    if (ask_window)
        return true;
    if (!SDL_Init(SDL_INIT_VIDEO))
        return false;
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &room);
    fits = SDL_max(1, SDL_min(room.w / WIDE, room.h / HIGH));
    times = SDL_max(SDL_min(fits, 2), fits / 2);
    if (!SDL_CreateWindowAndRenderer(TITLE, times * WIDE, times * HIGH, SDL_WINDOW_HIDDEN, &ask_window, &renderer))
        return false;
    officer = load(officer_png, sizeof officer_png);
    title = load(title_png, sizeof title_png);
    SDL_SetRenderScale(renderer, (float)times, (float)times);
    return officer && title;
}

void ask_close(void)
{
    if (!ask_window)
        return;
    SDL_DestroyRenderer(renderer);              /* and the pictures with it */
    SDL_DestroyWindow(ask_window);
    ask_window = NULL;
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
}

/* ---- The player */

static int button_at(float x, float y)          /* -1 = none */
{
    for (int i = 0; i < BUTTONS; i++)
        if (y >= BUTTON_TOP && y < BUTTON_TOP + BUTTON_HIGH && x >= (float)button_left(i)
            && x < (float)(button_left(i + 1) - BUTTON_GAP))
            return i;
    return -1;
}

/* Moves to another button; returns whether the chosen one is pressed. */
static bool key_pressed(const SDL_KeyboardEvent *key, int *chosen)
{
    int step = 0;

    switch (key->scancode) {
    case SDL_SCANCODE_LEFT:
        step = -1;
        break;
    case SDL_SCANCODE_RIGHT:
        step = 1;
        break;
    case SDL_SCANCODE_TAB:
        step = key->mod & SDL_KMOD_SHIFT ? -1 : 1;
        break;
    case SDL_SCANCODE_ESCAPE:
        *chosen = BUTTONS - 1;
        return true;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
        return !key->repeat;
    default:
        break;
    }
    *chosen = (*chosen + step + BUTTONS) % BUTTONS;
    return false;
}

int ask_player(const char *problem)
{
    SDL_Event event;
    int chosen = 0, below = -1;                 /* below the mouse when its button went down */

    if (!open_window()) {
        window_show_message("There is no window for the game.");
        return ANSWER_QUIT;
    }
    draw(problem, chosen);
    SDL_ShowWindow(ask_window);
    while (SDL_WaitEvent(&event)) {
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            if (key_pressed(&event.key, &chosen))
                return answers[chosen];
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (button_at(event.motion.x, event.motion.y) >= 0)
                chosen = button_at(event.motion.x, event.motion.y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            below = button_at(event.button.x, event.button.y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (below >= 0 && below == button_at(event.button.x, event.button.y))
                return answers[below];
            break;
        case SDL_EVENT_QUIT:
            return ANSWER_QUIT;
        }
        draw(problem, chosen);
    }
    return ANSWER_QUIT;
}
