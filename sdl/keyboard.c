/* The keyboard. A key first causes the interrupt of the game (lowlevel/keyboard.c). Then the BIOS turns it into a
 * character, and keeps that until the program asks for it. */
#include "pc.h"
#include "../game/game.h"

bool keyboard_is_for_text;

void keyboard_for_text(bool on)
{
    keyboard_is_for_text = on;
}

enum { RELEASED = 0x80, WITH_ALT = 0x50 };      /* added to the number of a key; the second one only to special keys */

/* The keys of the first PC, in the order of their numbers: from 1 on */
static const SDL_Scancode keys[] = {
    SDL_SCANCODE_ESCAPE, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6,
    SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_0, SDL_SCANCODE_MINUS, SDL_SCANCODE_EQUALS,
    SDL_SCANCODE_BACKSPACE,
    SDL_SCANCODE_TAB, SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T, SDL_SCANCODE_Y,
    SDL_SCANCODE_U, SDL_SCANCODE_I, SDL_SCANCODE_O, SDL_SCANCODE_P, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_RIGHTBRACKET,
    SDL_SCANCODE_RETURN,
    SDL_SCANCODE_LCTRL, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_H,
    SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L, SDL_SCANCODE_SEMICOLON, SDL_SCANCODE_APOSTROPHE, SDL_SCANCODE_GRAVE,
    SDL_SCANCODE_LSHIFT, SDL_SCANCODE_BACKSLASH, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_V,
    SDL_SCANCODE_B, SDL_SCANCODE_N, SDL_SCANCODE_M, SDL_SCANCODE_COMMA, SDL_SCANCODE_PERIOD, SDL_SCANCODE_SLASH,
    SDL_SCANCODE_RSHIFT,
    SDL_SCANCODE_KP_MULTIPLY, SDL_SCANCODE_LALT, SDL_SCANCODE_SPACE, SDL_SCANCODE_CAPSLOCK,
    SDL_SCANCODE_F1, SDL_SCANCODE_F2, SDL_SCANCODE_F3, SDL_SCANCODE_F4, SDL_SCANCODE_F5, SDL_SCANCODE_F6, SDL_SCANCODE_F7,
    SDL_SCANCODE_F8, SDL_SCANCODE_F9, SDL_SCANCODE_F10, SDL_SCANCODE_NUMLOCKCLEAR, SDL_SCANCODE_SCROLLLOCK,
    SDL_SCANCODE_KP_7, SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_9, SDL_SCANCODE_KP_MINUS,
    SDL_SCANCODE_KP_4, SDL_SCANCODE_KP_5, SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_PLUS,
    SDL_SCANCODE_KP_1, SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_3, SDL_SCANCODE_KP_0, SDL_SCANCODE_KP_PERIOD
};

/* Keys that came later have the number of the one that did the same before. */
static const struct { SDL_Scancode key, same_as; } later_keys[] = {
    { SDL_SCANCODE_HOME, SDL_SCANCODE_KP_7 }, { SDL_SCANCODE_UP, SDL_SCANCODE_KP_8 },
    { SDL_SCANCODE_PAGEUP, SDL_SCANCODE_KP_9 }, { SDL_SCANCODE_LEFT, SDL_SCANCODE_KP_4 },
    { SDL_SCANCODE_RIGHT, SDL_SCANCODE_KP_6 }, { SDL_SCANCODE_END, SDL_SCANCODE_KP_1 },
    { SDL_SCANCODE_DOWN, SDL_SCANCODE_KP_2 }, { SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_KP_3 },
    { SDL_SCANCODE_INSERT, SDL_SCANCODE_KP_0 }, { SDL_SCANCODE_DELETE, SDL_SCANCODE_KP_PERIOD },
    { SDL_SCANCODE_KP_ENTER, SDL_SCANCODE_RETURN }, { SDL_SCANCODE_KP_DIVIDE, SDL_SCANCODE_SLASH },
    { SDL_SCANCODE_RCTRL, SDL_SCANCODE_LCTRL }, { SDL_SCANCODE_RALT, SDL_SCANCODE_LALT }
};

/* ---- The BIOS */

enum { KEYS_KEPT = 15 };
static struct { uint8_t character, number; } kept[KEYS_KEPT];
static int kept_count;

static void keep(uint8_t character, uint8_t number)
{
    if (kept_count < KEYS_KEPT) {
        kept[kept_count].character = character;
        kept[kept_count++].number = number;
    }
}

bool bios_key(uint8_t *character, uint8_t *number)
{
    let_time_pass();
    if (kept_count == 0)
        return false;
    *character = kept[0].character;
    *number = kept[0].number;
    SDL_memmove(kept, kept + 1, (size_t)--kept_count * sizeof *kept);
    return true;
}

/* Its byte for the keys that change others, one bit for each */
static uint8_t shift_byte(SDL_Keymod state)
{
    return (uint8_t)((state & SDL_KMOD_RSHIFT ? 1 : 0) | (state & SDL_KMOD_LSHIFT ? 2 : 0) | (state & SDL_KMOD_CTRL ? 4 : 0)
                     | (state & SDL_KMOD_ALT ? 8 : 0) | (state & SDL_KMOD_SCROLL ? 0x10 : 0)
                     | (state & SDL_KMOD_NUM ? 0x20 : 0) | (state & SDL_KMOD_CAPS ? 0x40 : 0));
}

/* ---- What a key means */

static uint8_t number_of(SDL_Scancode key)
{
    for (size_t i = 0; i < SDL_arraysize(later_keys); i++)
        if (later_keys[i].key == key)
            key = later_keys[i].same_as;
    for (size_t i = 0; i < SDL_arraysize(keys); i++)
        if (keys[i] == key)
            return (uint8_t)(i + 1);
    return 0;
}

/* The character of a key on the player's own keyboard; 0 if it has none. What SDL calls a key is its character, as far
 * as it has one in ASCII. */
static uint8_t character_of(SDL_Scancode key, SDL_Keymod state)
{
    static const char number_block[] = "/*-+\r1234567890.";     /* in the order of SDL */
    SDL_Keycode code;

    if (key >= SDL_SCANCODE_KP_DIVIDE && key <= SDL_SCANCODE_KP_PERIOD) {
        bool two_uses = key >= SDL_SCANCODE_KP_1;

        return two_uses && !(state & SDL_KMOD_NUM) ? 0 : (uint8_t)number_block[key - SDL_SCANCODE_KP_DIVIDE];
    }
    code = SDL_GetKeyFromScancode(key, state, false);
    if (code >= SDLK_DELETE)
        return 0;
    return (uint8_t)(state & SDL_KMOD_CTRL && code >= '@' ? code & 0x1F : code);
}

/* The keys for the layers above the letters: they do nothing but change others. */
static bool only_changes_others(uint8_t number)
{
    enum { CTRL = 0x1D, LEFT_SHIFT = 0x2A, RIGHT_SHIFT = 0x36, ALT = 0x38, CAPS_LOCK = 0x3A, NUM_LOCK = 0x45, SCROLL_LOCK };

    return number == CTRL || number == LEFT_SHIFT || number == RIGHT_SHIFT || number == ALT || number == CAPS_LOCK
           || number == NUM_LOCK || number == SCROLL_LOCK;
}

void keyboard_event(const SDL_KeyboardEvent *event)
{
    enum { FIRST_SPECIAL = 0x47 };              /* the arrows and their neighbours */
    uint8_t number = number_of(event->scancode), character;
    bool alt = (event->mod & SDL_KMOD_ALT) && !(event->mod & SDL_KMOD_CTRL);       /* both together make other characters */

    if (number == 0)
        return;
    keyboard_interrupt(event->down ? number : number | RELEASED, shift_byte(event->mod));
    if (!event->down || only_changes_others(number))
        return;
    character = character_of(event->scancode, event->mod);
    if (alt)
        keep(0, number >= FIRST_SPECIAL ? number + WITH_ALT : number);
    else
        keep(character, number);
}
