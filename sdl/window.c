/* The window with the monitor of the PC in it. */
#include "pc.h"
#include "../game/game.h"

/* All places in the window are counted in this size, and SDL fits it in. The screen filled a monitor of 4:3, so its
 * pixels were a little higher than wide. */
enum { VIEW_WIDTH = 640, VIEW_HEIGHT = 480 };

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *screen;

static bool make_screen(void)
{
    SDL_DestroyTexture(screen);
    screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_COLUMNS, SCREEN_ROWS);
    return screen && SDL_SetTextureScaleMode(screen, SDL_SCALEMODE_PIXELART);
}

/* Returns whether there is something new to see */
static bool draw(bool again)
{
    const uint32_t *picture;

    if (!monitor_picture(&picture) && !again)
        return false;
    SDL_UpdateTexture(screen, NULL, picture, SCREEN_COLUMNS * sizeof *picture);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    return SDL_RenderTexture(renderer, screen, NULL, NULL);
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

/* ---- The mouse. The game draws a pointer of its own, so there is no other one in the window. */

void window_place(int x, int y, float *window_x, float *window_y)
{
    SDL_RenderCoordinatesToWindow(renderer, ((float)x + 0.5f) * VIEW_WIDTH / SCREEN_COLUMNS,
                                  ((float)y + 0.5f) * VIEW_HEIGHT / SCREEN_ROWS, window_x, window_y);
}

/* Only while it is in this window: the player may be doing something else. */
void window_move_mouse(int x, int y)
{
    float window_x, window_y;

    if (SDL_GetMouseFocus() == window && SDL_GetKeyboardFocus() == window) {
        window_place(x, y, &window_x, &window_y);
        SDL_WarpMouseInWindow(window, window_x, window_y);
    }
}

static void move(float view_x, float view_y)
{
    mouse_moved(view_x * SCREEN_COLUMNS / VIEW_WIDTH, view_y * SCREEN_ROWS / VIEW_HEIGHT);
}

/* ---- Events */

static bool player_really_leaves(void)
{
    const SDL_MessageBoxButtonData buttons[] = {
        { 0, true, "Leave" },
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, false, "Go on playing" }
    };
    int answer = false;

    SDL_ShowMessageBox(&(SDL_MessageBoxData){
        .flags = SDL_MESSAGEBOX_WARNING, .window = window, .title = TITLE, .buttons = buttons, .numbuttons = 2,
        .message = "Do you want to leave the game? What you have not saved will be lost." }, &answer);
    return answer == true;
}

static bool is_for_full_screen(const SDL_KeyboardEvent *key)
{
    return key->scancode == SDL_SCANCODE_F11 || (key->scancode == SDL_SCANCODE_RETURN && key->mod & SDL_KMOD_ALT);
}

void window_handle_events(void)
{
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (!is_for_full_screen(&event.key))
                keyboard_event(&event.key);
            else if (event.key.down && !event.key.repeat)
                SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
            break;
        case SDL_EVENT_MOUSE_MOTION:
            move(event.motion.x, event.motion.y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            move(event.button.x, event.button.y);
            mouse_button_event(event.button.button, event.button.down);
            break;
        case SDL_EVENT_RENDER_DEVICE_RESET:     /* the graphics card has lost everything */
            make_screen();
            window_show_picture(true);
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
    SDL_AddEventWatch(draw_at_once, NULL);
    return SDL_SetRenderLogicalPresentation(renderer, VIEW_WIDTH, VIEW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX) && make_screen();
}
