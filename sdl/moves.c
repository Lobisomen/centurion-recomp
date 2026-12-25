/* What the keys do in the arena, the chariot race and a naval battle. The game knows only the arrows, Space, Enter and R
 * there, some of them two at a time. The player can choose one key for each move instead. */
#include "pc.h"

const Move moves[MOVES] = {
    { FIGHT_ARENA, "Forward", "arena_forward", KEY_LEFT, NO_KEY }, { FIGHT_ARENA, "Back", "arena_back", KEY_RIGHT, NO_KEY },
    { FIGHT_ARENA, "Block quick", "arena_block_quick", KEY_DOWN, NO_KEY },
    { FIGHT_ARENA, "Block slow", "arena_block_slow", KEY_UP, NO_KEY },
    { FIGHT_ARENA, "Quick attack", "arena_quick_attack", KEY_DOWN, KEY_LEFT },
    { FIGHT_ARENA, "Slow attack", "arena_slow_attack", KEY_UP, KEY_LEFT },
    { FIGHT_RACE, "Steer left", "race_left", KEY_LEFT, NO_KEY }, { FIGHT_RACE, "Steer right", "race_right", KEY_RIGHT, NO_KEY },
    { FIGHT_RACE, "Whip horses", "race_whip", KEY_UP, NO_KEY }, { FIGHT_RACE, "Slow down", "race_slow_down", KEY_DOWN, NO_KEY },
    { FIGHT_RACE, "Hit left", "race_hit_left", KEY_UP, KEY_LEFT }, { FIGHT_RACE, "Hit right", "race_hit_right", KEY_UP, KEY_RIGHT },
    { FIGHT_NAVAL, "Faster", "naval_faster", KEY_UP, NO_KEY }, { FIGHT_NAVAL, "Slower", "naval_slower", KEY_DOWN, NO_KEY },
    { FIGHT_NAVAL, "Turn left", "naval_left", KEY_LEFT, NO_KEY }, { FIGHT_NAVAL, "Turn right", "naval_right", KEY_RIGHT, NO_KEY },
    { FIGHT_NAVAL, "Long shot", "naval_long_shot", KEY_LEFT_CLICK, NO_KEY },
    { FIGHT_NAVAL, "Boarding ramp", "naval_board", KEY_RIGHT_CLICK, NO_KEY }, { FIGHT_NAVAL, "Retreat", "naval_retreat", NO_KEY, NO_KEY }
};

static Fight fight_now;

void keys_for_fight(Fight fight)
{
    fight_now = fight;
}

bool shortcut_is(Shortcut one, Shortcut other)
{
    return one.key == other.key && one.ctrl == other.ctrl;
}

/* The one that makes an r, wherever that is on the player's keyboard */
static Shortcut key_of_retreat(void)
{
    return (Shortcut){ SDL_GetScancodeFromKey('r', NULL), false };
}

Shortcut move_usual_key(const Settings *of, int move)
{
    if (moves[move].with != NO_KEY)
        return (Shortcut){ SDL_SCANCODE_UNKNOWN, false };
    return moves[move].key == NO_KEY ? key_of_retreat() : of->keys[moves[move].key];
}

Shortcut move_key(const Settings *of, int move)
{
    return of->moves[move].key != SDL_SCANCODE_UNKNOWN ? of->moves[move] : move_usual_key(of, move);
}

/* The key for a move of one arrow */
static void name_of_arrow(const Settings *of, Fight fight, int arrow, char *name, size_t size)
{
    for (int i = 0; i < MOVES; i++)
        if (moves[i].fight == fight && moves[i].key == arrow && moves[i].with == NO_KEY)
            shortcut_name(move_key(of, i), name, size);
}

void move_name(const Settings *of, int move, char *name, size_t size)
{
    const Shortcut key = move_key(of, move);
    char with[64] = "";

    if (key.key != SDL_SCANCODE_UNKNOWN) {
        shortcut_name(key, name, size);
        return;
    }
    *name = '\0';
    name_of_arrow(of, moves[move].fight, moves[move].key, name, size);
    name_of_arrow(of, moves[move].fight, moves[move].with, with, sizeof with);
    SDL_strlcat(name, "+", size);
    SDL_strlcat(name, with, size);
}

/* Those with a key of their own come first: another move may still have the same one from the usual keys. */
int move_find(const SDL_KeyboardEvent *event)
{
    for (int own = 1; own >= 0; own--)
        for (int ctrl = 1; ctrl >= 0; ctrl--)
            for (int i = 0; i < MOVES; i++) {
                const Shortcut key = move_key(&settings, i);

                if (moves[i].fight == fight_now && (settings.moves[i].key != SDL_SCANCODE_UNKNOWN) == own && key.ctrl == ctrl
                    && key.key != SDL_SCANCODE_UNKNOWN && key.key == event->scancode && (!ctrl || event->mod & SDL_KMOD_CTRL))
                    return i;
            }
    return -1;
}

SDL_Scancode move_told(int move)
{
    return moves[move].key == NO_KEY ? key_of_retreat().key : settings_default.keys[moves[move].key].key;
}

SDL_Scancode move_told_with(int move)
{
    return moves[move].with == NO_KEY ? SDL_SCANCODE_UNKNOWN : settings_default.keys[moves[move].with].key;
}

bool move_has_moved(const SDL_KeyboardEvent *event, int action)
{
    for (int i = 0; i < MOVES; i++)
        if (moves[i].fight == fight_now && moves[i].with == NO_KEY && settings.moves[i].key != SDL_SCANCODE_UNKNOWN
            && (moves[i].key == NO_KEY ? event->scancode == key_of_retreat().key : moves[i].key == action))
            return true;
    return false;
}
