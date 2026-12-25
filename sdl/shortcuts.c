/* The keys that the player can change. The game knows only those of 1990, so it gets the one that a key stands for. */
#include "pc.h"

/* For each key that is down: which one or two the game believes it to be, and what it does not hear or only believes of
 * Ctrl. */
static struct {
    SDL_Scancode keys[2];
    SDL_Keymod off, on;
} told[SDL_SCANCODE_COUNT];

static void game_hears(SDL_KeyboardEvent event)
{
    const SDL_Scancode pressed = event.scancode;

    event.mod = (event.mod & ~told[pressed].off) | told[pressed].on;
    for (int i = 0; i < 2; i++)
        if (told[pressed].keys[i]) {
            event.scancode = told[pressed].keys[i];
            keyboard_event(&event);
        }
}

static bool is_told(SDL_Scancode key)
{
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++)
        if (told[i].keys[0] == key || told[i].keys[1] == key)
            return true;
    return false;
}

/* The game hears that a key is let go only when no other one stands for the same. */
static void let_go(SDL_KeyboardEvent event)
{
    const SDL_Scancode was[2] = { told[event.scancode].keys[0], told[event.scancode].keys[1] };

    SDL_zero(told[event.scancode]);
    for (int i = 0; i < 2; i++)
        if (was[i] && !is_told(was[i])) {
            event.scancode = was[i];
            keyboard_event(&event);
        }
}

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
    SDL_Scancode now = pressed, with = SDL_SCANCODE_UNKNOWN;
    SDL_Keymod off = SDL_KMOD_NONE, on = SDL_KMOD_NONE;
    int action, move;

    if (pressed >= SDL_SCANCODE_COUNT)
        return -1;
    if (!event.down) {
        if (told[pressed].keys[0])
            let_go(event);
        else
            keyboard_event(&event);
        return -1;
    }
    if (event.repeat) {
        game_hears(event);                            /* nothing if it went down before the game was there to see it */
        return -1;
    }
    if (pressed == SDL_SCANCODE_RETURN && event.mod & SDL_KMOD_ALT)
        return KEY_BORDERLESS;
    action = find(settings.keys, KEYS, &event);
    move = move_find(&event);
    if (keyboard_is_for_text && (is_for_typing(&event) || action == KEY_LEFT_CLICK || action == KEY_RIGHT_CLICK))
        action = -1;                            /* a name is typed as on any other keyboard */
    else if (action >= KEYS_OF_GAME)
        return action;
    else if (action != KEY_SOUND && move >= 0) {
        now = move_told(move);
        with = move_told_with(move);
        if (move_key(&settings, move).ctrl)
            off = SDL_KMOD_CTRL;
    } else if (action != KEY_SOUND && move_has_moved(&event, action))
        return -1;
    else if (action >= 0) {
        now = settings_default.keys[action].key;
        if (settings.keys[action].ctrl)
            off = SDL_KMOD_CTRL;
        if (settings_default.keys[action].ctrl)
            on = SDL_KMOD_LCTRL;
    } else if (find(settings_default.keys, KEYS_OF_GAME, &event) >= 0
               && !(keyboard_is_for_text && !(event.mod & SDL_KMOD_CTRL)))
        return -1;                              /* another key does that now */
    told[pressed].keys[0] = now;
    told[pressed].keys[1] = with;
    told[pressed].off = off;
    told[pressed].on = on;
    game_hears(event);
    return -1;
}

void shortcuts_let_go(void)
{
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++)
        if (told[i].keys[0])
            let_go((SDL_KeyboardEvent){ .type = SDL_EVENT_KEY_UP, .scancode = (SDL_Scancode)i });
}
