/* The window with the monitor of the PC in it. */
#include "pc.h"
#include "../game/game.h"

/* All places in the window are counted in this size, and SDL fits it in. The screen filled a monitor of 4:3, so its
 * pixels were a little higher than wide. */
enum { VIEW_WIDTH = 640, VIEW_HEIGHT = 480 };

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *screen, *cursor;

static bool make_screen(void)
{
    glide_forget();
    SDL_DestroyTexture(cursor);
    cursor = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, CURSOR_ROOM, CURSOR_ROOM);
    SDL_SetTextureScaleMode(cursor, SDL_SCALEMODE_PIXELART);
    SDL_SetTextureBlendMode(cursor, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_DestroyTexture(screen);
    screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_COLUMNS, SCREEN_ROWS);
    return screen && SDL_SetTextureScaleMode(screen, SDL_SCALEMODE_PIXELART);
}

void window_rebuild(void)
{
    const uint32_t *picture;

    make_screen();
    monitor_picture(&picture);
    SDL_UpdateTexture(screen, NULL, picture, SCREEN_COLUMNS * sizeof *picture);
    window_show_picture(true);
}

/* Behind the settings. The game stands still, so its last picture is still in the texture. */
void window_draw_behind(int wide, int high)
{
    float fits = SDL_min((float)wide / VIEW_WIDTH, (float)high / VIEW_HEIGHT);
    SDL_FRect place = { .w = VIEW_WIDTH * fits, .h = VIEW_HEIGHT * fits };

    place.x = ((float)wide - place.w) / 2;
    place.y = ((float)high - place.h) / 2;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    SDL_SetTextureColorMod(screen, 0x60, 0x60, 0x60);
    SDL_RenderTexture(renderer, screen, NULL, &place);
    SDL_SetTextureColorMod(screen, 0xFF, 0xFF, 0xFF);
    glide_draw(renderer, &place, 0x60);
}

/* ---- The smooth cursor. It is as large as the one in the picture, but can be at every pixel of the window. */

typedef struct {
    bool seen;
    float x, y;                                 /* its left upper corner */
} CursorPlace;

static CursorPlace cursor_drawn;

static float to_pixel(float view, float start, float scale)
{
    return (SDL_roundf(start + view * scale) - start) / scale;
}

static CursorPlace cursor_now(void)
{
    CursorPlace now = { .seen = cursor_is_over_picture() };
    SDL_FRect fits;

    if (now.seen && SDL_GetRenderLogicalPresentationRect(renderer, &fits) && fits.w > 0) {
        float scale = fits.w / VIEW_WIDTH;

        mouse_cursor_place(&now.x, &now.y);
        now.x = to_pixel((now.x - 0.5f - (float)cursor_shape->hotspot_x) * VIEW_WIDTH / SCREEN_COLUMNS, fits.x, scale);
        now.y = to_pixel((now.y - 0.5f - (float)cursor_shape->hotspot_y) * VIEW_HEIGHT / SCREEN_ROWS, fits.y, scale);
    }
    return now;
}

static bool cursor_has_moved(void)
{
    CursorPlace now = cursor_now();

    return now.seen != cursor_drawn.seen || now.x != cursor_drawn.x || now.y != cursor_drawn.y;
}

static void draw_cursor(void)
{
    const float WIDE = (float)VIEW_WIDTH / SCREEN_COLUMNS, HIGH = (float)VIEW_HEIGHT / SCREEN_ROWS;
    uint32_t pixels[CURSOR_ROOM][CURSOR_ROOM];

    cursor_drawn = cursor_now();
    if (cursor_drawn.seen && monitor_cursor(pixels)) {
        SDL_UpdateTexture(cursor, NULL, pixels, sizeof *pixels);
        SDL_RenderTexture(renderer, cursor, NULL, &(SDL_FRect){ cursor_drawn.x - WIDE, cursor_drawn.y - HIGH,
                                                                CURSOR_ROOM * WIDE, CURSOR_ROOM * HIGH });
    }
}

static bool draw_screen(void)
{
    bool good;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    good = SDL_RenderTexture(renderer, screen, NULL, NULL);
    glide_draw(renderer, &(SDL_FRect){ 0, 0, VIEW_WIDTH, VIEW_HEIGHT }, 0xFF);
    draw_cursor();
    return good;
}

/* The picture stays as it is until window_show_picture comes. */
bool window_show_cursor(void)
{
    if (tabs_open || !cursor_has_moved())
        return false;
    draw_screen();
    SDL_RenderPresent(renderer);
    return true;
}

/* Twice as often as the monitor shows a picture, so that what it shows is never old. */
uint64_t window_cursor_time(void)
{
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    float pictures = mode && mode->refresh_rate > 0 ? mode->refresh_rate : 60;

    return (uint64_t)(SDL_NS_PER_SECOND / (2 * pictures));
}

/* ---- The picture */

/* If many pictures come after none, as when the player moves the mouse again, Windows can hold them up for as long as 50 ms. That was
 * measured in a window, with Direct3D 11 and 12. So the window in front gets the same picture again and again, as from a VGA card. */
static bool needs_pictures(void)
{
    return SDL_GetKeyboardFocus() == window && SDL_strcmp(SDL_GetRendererName(renderer), SDL_SOFTWARE_RENDERER) != 0;
}

/* Returns whether there is something to show */
static bool draw(bool again)
{
    const uint32_t *picture;

    if (tabs_open) {
        if (again)
            tabs_draw();
        return again;
    }
    if (!monitor_picture(&picture) && !again && !cursor_has_moved() && !glide_is_on())
        return needs_pictures() && draw_screen();
    SDL_UpdateTexture(screen, NULL, picture, SCREEN_COLUMNS * sizeof *picture);
    return draw_screen();
}

void window_show_picture(bool again)
{
    if (draw(again))
        SDL_RenderPresent(renderer);
}

void window_show_message(const char *text)
{
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, TITLE, text, window);
}

/* ---- The mouse. The game has a cursor of its own, so there is no other one in the window. */

void window_place(int x, int y, float *window_x, float *window_y)
{
    SDL_RenderCoordinatesToWindow(renderer, ((float)x + 0.5f) * VIEW_WIDTH / SCREEN_COLUMNS,
                                  ((float)y + 0.5f) * VIEW_HEIGHT / SCREEN_ROWS, window_x, window_y);
}

/* If the mouse has a speed of its own, Windows only says how far it has moved, and its pointer stays in the window. */
static bool own_speed(void)
{
    return SDL_GetWindowRelativeMouseMode(window);
}

/* Only while it is in this window: the player may be doing something else. */
void window_move_mouse(int x, int y)
{
    float window_x, window_y;

    if (!own_speed() && SDL_GetMouseFocus() == window && SDL_GetKeyboardFocus() == window) {
        window_place(x, y, &window_x, &window_y);
        SDL_WarpMouseInWindow(window, window_x, window_y);
    }
}

static void move(float view_x, float view_y)
{
    mouse_moved(view_x * SCREEN_COLUMNS / VIEW_WIDTH, view_y * SCREEN_ROWS / VIEW_HEIGHT);
}

static void move_by(float view_x, float view_y)
{
    float speed = (float)settings.mouse_speed / SPEED_NORMAL;

    mouse_moved_by(view_x * speed * SCREEN_COLUMNS / VIEW_WIDTH, view_y * speed * SCREEN_ROWS / VIEW_HEIGHT);
}

/* ---- Events */

static bool player_really_leaves(void)
{
    const SDL_MessageBoxButtonData buttons[] = {
        { 0, true, "Quit" },
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, false, "Keep playing" }
    };
    int answer = false;

    SDL_ShowMessageBox(&(SDL_MessageBoxData){
        .flags = SDL_MESSAGEBOX_WARNING, .window = window, .title = TITLE, .buttons = buttons, .numbuttons = 2,
        .message = "Quit the game? Any progress since your last save will be lost." }, &answer);
    return answer == true;
}

static bool is_borderless(void)
{
    return SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
}

void window_use_settings(void)
{
    char key[64], title[sizeof TITLE + sizeof key + 20];

    shortcut_name(settings.keys[KEY_SETTINGS], key, sizeof key);
    SDL_snprintf(title, sizeof title, "%s - %s for settings", TITLE, key);
    SDL_SetWindowTitle(window, title);
    if (is_borderless() != settings.borderless)
        SDL_SetWindowFullscreen(window, settings.borderless);
    SDL_SetWindowRelativeMouseMode(window, settings.mouse_speed != SPEED_NORMAL);
}

/* The game does not notice that time passes. */
static void ask_for_settings(void)
{
    float x, y;

    shortcuts_let_go();
    mouse_let_go();
    settings.borderless = is_borderless();
    SDL_SetWindowRelativeMouseMode(window, false);
    SDL_ShowCursor();
    tabs_run(window, renderer);
    SDL_HideCursor();
    SDL_SetRenderLogicalPresentation(renderer, VIEW_WIDTH, VIEW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    window_use_settings();
    window_show_picture(true);
    if (!own_speed() && SDL_GetMouseFocus() == window) {
        SDL_GetMouseState(&x, &y);
        SDL_RenderCoordinatesFromWindow(renderer, x, y, &x, &y);
        move(x, y);
    }
}

static void handle_key(const SDL_KeyboardEvent *key)
{
    switch (shortcut_event(*key)) {
    case KEY_BORDERLESS:
        SDL_SetWindowFullscreen(window, !is_borderless());
        break;
    case KEY_SETTINGS:
        ask_for_settings();
        break;
    }
}

void window_handle_events(void)
{
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            handle_key(&event.key);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (own_speed())
                move_by(event.motion.xrel, event.motion.yrel);
            else
                move(event.motion.x, event.motion.y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (!own_speed())
                move(event.button.x, event.button.y);
            mouse_button_event(event.button.button, event.button.down);
            break;
        case SDL_EVENT_RENDER_DEVICE_RESET:
            window_rebuild();
            break;
        case SDL_EVENT_QUIT:
            if (player_really_leaves())
                game_quit(0);
            break;
        }
    }
}

/* While the player drags an edge of the window, Windows does not return to the program. But it says that there is
 * something to draw. */
static bool SDLCALL draw_at_once(void *unused, SDL_Event *event)
{
    (void)unused;
    if (event->type == SDL_EVENT_WINDOW_EXPOSED && SDL_IsMainThread())
        window_show_picture(true);
    return true;
}

/* ---- The start */

bool window_open(void)
{
    enum { WIDTH = VIEW_WIDTH / 2, HEIGHT = VIEW_HEIGHT / 2 };      /* the smallest one */
    SDL_Rect room = { 0, 0, VIEW_WIDTH * 10 / 9, VIEW_HEIGHT * 10 / 9 };
    int times;

    if (!SDL_Init(SDL_INIT_VIDEO))
        return false;
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &room);
    times = SDL_max(1, SDL_min(room.w * 9 / 10 / WIDTH, room.h * 9 / 10 / HEIGHT));
    if (!SDL_CreateWindowAndRenderer(TITLE, times * WIDTH, times * HEIGHT, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                     &window, &renderer))
        return false;
    SDL_SetWindowMinimumSize(window, WIDTH, HEIGHT);
    SDL_HideCursor();
    if (!SDL_SetRenderLogicalPresentation(renderer, VIEW_WIDTH, VIEW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX) || !make_screen())
        return false;
    SDL_AddEventWatch(draw_at_once, NULL);
    SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "1");     /* 100% is as fast as everywhere else */
    window_use_settings();
    return true;
}
