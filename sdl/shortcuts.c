/* The keys that the player can change. The game knows only those of 1990, so it gets the one that a key stands for. */
#include "pc.h"

static SDL_Scancode told[SDL_SCANCODE_COUNT];   /* for each key that is down: which one the game believes it to be */

static bool fits(const Shortcut *shortcut, const SDL_KeyboardEvent *event)
{
    return shortcut->key == event->scancode && (!shortcut->ctrl || event->mod & SDL_KMOD_CTRL);
}

/* -1 = none. Those with Ctrl come first, because the others do not care about it. */
static int find(const Shortcut *shortcuts, int count, const SDL_KeyboardEvent *event)
{
    for (int ctrl = 1; ctrl >= 0; ctrl--)
        for (int i = 0; i < count; i++)
            if (shortcuts[i].ctrl == ctrl && fits(&shortcuts[i], event))
                return i;
    return -1;
}

/* Whether typing a text needs this key: it makes a letter, or it is Enter or Backspace. */
static bool is_for_typing(const SDL_KeyboardEvent *event)
{
    SDL_Keycode code = SDL_GetKeyFromScancode(event->scancode, SDL_KMOD_NONE, false);

    if (event->scancode == SDL_SCANCODE_RETURN || event->scancode == SDL_SCANCODE_KP_ENTER || event->scancode == SDL_SCANCODE_BACKSPACE)
        return true;
    if (event->scancode >= SDL_SCANCODE_KP_1 && event->scancode <= SDL_SCANCODE_KP_PERIOD)
        return event->mod & SDL_KMOD_NUM;
    if (event->scancode >= SDL_SCANCODE_KP_DIVIDE && event->scancode <= SDL_SCANCODE_KP_PLUS)
        return true;
    return !(event->mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT)) && code >= ' ' && code < SDLK_DELETE;
}

int shortcut_event(SDL_KeyboardEvent event)
{
    const SDL_Scancode pressed = event.scancode;
    int action;

    if (pressed >= SDL_SCANCODE_COUNT)
        return -1;
    if (!event.down) {
        if (told[pressed])
            event.scancode = told[pressed];
        told[pressed] = SDL_SCANCODE_UNKNOWN;
        keyboard_event(&event);
        return -1;
    }
    if (event.repeat && !told[pressed])
        return -1;                              /* it went down before the game was there to see it */
    if (pressed == SDL_SCANCODE_RETURN && event.mod & SDL_KMOD_ALT)
        return KEY_BORDERLESS;
    action = find(settings.keys, KEYS, &event);
    if (keyboard_is_for_text && (is_for_typing(&event) || action == KEY_LEFT_CLICK || action == KEY_RIGHT_CLICK))
        action = -1;                            /* a name is typed as on any other keyboard */
    else if (action >= KEYS_OF_GAME)
        return action;
    else if (action >= 0) {
        event.scancode = settings_default.keys[action].key;
        if (settings.keys[action].ctrl)
            event.mod &= ~SDL_KMOD_CTRL;
        if (settings_default.keys[action].ctrl)
            event.mod |= SDL_KMOD_LCTRL;
    } else if (find(settings_default.keys, KEYS_OF_GAME, &event) >= 0
               && !(keyboard_is_for_text && !(event.mod & SDL_KMOD_CTRL)))
        return -1;                              /* another key does that now */
    told[pressed] = event.scancode;
    keyboard_event(&event);
    return -1;
}

void shortcuts_let_go(void)
{
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++)
        if (told[i]) {
            keyboard_event(&(SDL_KeyboardEvent){ .type = SDL_EVENT_KEY_UP, .scancode = told[i] });
            told[i] = SDL_SCANCODE_UNKNOWN;
        }
}
