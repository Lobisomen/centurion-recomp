/* The window that asks for the player's copy of the game. It looks like the boxes in the game, but its pictures and
 * letters are our own, because those of the game are still to be found. */
#include "pc.h"
#include "stone.h"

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

SDL_Window *ask_window;
static SDL_Renderer *renderer;
static SDL_Texture *officer, *title;

static const char *const names[BUTTONS] = { "Choose folder...", "Quit" };
static const int answers[BUTTONS] = { ANSWER_BROWSE, ANSWER_QUIT };

/* ---- Drawing */

static void draw_picture(SDL_Texture *picture, int x, int y, int wide, int high)
{
    SDL_RenderTexture(renderer, picture, NULL, &(SDL_FRect){ (float)x, (float)y, (float)wide, (float)high });
}

/* In several lines, broken between words, or anywhere, as names of folders need it. Returns where the next line is. */
static int draw_lines(const char *text, int y, uint32_t color, bool anywhere)
{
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
        stone_text(line, TEXT_LEFT, y, color);
        y += LINE;
        text = end + (!anywhere && *end == ' ');
    }
    return y;
}

/* The name of a folder has room for two lines. If it is longer, its middle is left out. */
static int draw_place(const char *place, int y)
{
    char *shorter = stone_shorten(place, 2 * TEXT_WIDTH - 20);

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
    stone_button(button_left(button), BUTTON_TOP, font_width(names[button]) + 2 * BUTTON_EDGE, BUTTON_HIGH, names[button], chosen);
}

/* `problem` is what is wrong, and in the next line where */
static void draw(const char *problem, int chosen)
{
    enum { EDGE = 6, PICTURE_TOP = 19, TITLE_LEFT = 97, TITLE_TOP = 14, NAME_LEFT = 168, NAME_TOP = 69 };
    const char *place = problem ? strchr(problem, '\n') : NULL;
    int y = TEXT_TOP;

    stone_begin(renderer, 0, 0);
    stone_fill(0, 0, WIDE, HIGH, BLACK);
    stone_box(EDGE, EDGE, WIDE - 2 * EDGE, HIGH - 2 * EDGE);
    stone_fill(TEXT_LEFT, PICTURE_TOP, OFFICER + 4, OFFICER + 4, DARK);
    stone_fill(TEXT_LEFT, PICTURE_TOP + OFFICER + 3, OFFICER + 4, 1, WHITE);
    stone_fill(TEXT_LEFT + OFFICER + 3, PICTURE_TOP, 1, OFFICER + 4, WHITE);
    draw_picture(officer, TEXT_LEFT + 2, PICTURE_TOP + 2, OFFICER, OFFICER);
    draw_picture(title, TITLE_LEFT, TITLE_TOP, title->w / 2, title->h / 2);        /* its points are finer */
    stone_heading("D E F E N D E R   O F   R O M E", NAME_LEFT, NAME_TOP);
    if (place) {
        char *what = SDL_strndup(problem, (size_t)(place - problem));

        y = draw_lines(what, y, RED, false);
        y = draw_place(place + 1, y) + 4;
        SDL_free(what);
        draw_lines("Please choose another folder. The game must be version 1.00B, dated 29 May 1990.",
                   y, BLACK, false);
    } else {
        y = draw_lines("To play, you need your own copy of the original DOS game (version 1.00B, dated 29 May 1990).", y, BLACK, false) + 4;
        draw_lines("Choose the folder with your game files or floppy disk images. Your files won't be modified.",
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
