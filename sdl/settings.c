/* What the player has chosen. The file has one line for each setting that is not as it was at first: NAME=VALUE. */
#include "pc.h"

#include <string.h>

const int game_speeds[GAME_SPEEDS] = { 50, 60, 70, 80, 90, GAME_SPEED_NORMAL, 125, 150, 175, 200 };

const Settings settings_default = {
    .volume = 100, .mouse_speed = SPEED_NORMAL, .game_speed = GAME_SPEED_NORMAL,
    .skip_question = true, .smooth_cursor = true, .help_texts = true, .smoother_animations = true,
    .keys = { { SDL_SCANCODE_UP, false }, { SDL_SCANCODE_DOWN, false }, { SDL_SCANCODE_LEFT, false }, { SDL_SCANCODE_RIGHT, false },
              { SDL_SCANCODE_SPACE, false }, { SDL_SCANCODE_RETURN, false }, { SDL_SCANCODE_S, true }, { SDL_SCANCODE_F11, false },
              { SDL_SCANCODE_F1, false } }
};
Settings settings;

static const char *const yes_no[] = { "no", "yes", NULL };
static const char *const graphics_names[] = { "vga", "ega", "tandy", NULL };
static const char *const sound_names[] = { "adlib", "roland", "tandy", "speaker", NULL };
static const char *const display_names[] = { "windowed", "borderless", NULL };
static const char *const key_names[KEYS] = { "key_up", "key_down", "key_left", "key_right", "key_left_click", "key_right_click",
                                             "key_sound", "key_borderless", "key_settings" };
static const char CTRL[] = "Ctrl+";

/* ---- Reading. Whatever makes no sense is left out. */

static int number_of_name(const char *const *names, const char *name, int otherwise)
{
    for (int i = 0; names[i]; i++)
        if (SDL_strcasecmp(names[i], name) == 0)
            return i;
    return otherwise;
}

static int in_steps(const char *value, int least, int most, int step, int otherwise)
{
    if (!SDL_isdigit(*value))
        return otherwise;
    return (SDL_clamp(SDL_atoi(value), least, most) + step / 2) / step * step;
}

/* The nearest speed that the player could have chosen */
static int game_speed_near(const char *value, int otherwise)
{
    int percent = SDL_clamp(SDL_atoi(value), game_speeds[0], game_speeds[GAME_SPEEDS - 1]), i = 0;

    if (!SDL_isdigit(*value))
        return otherwise;
    while (i < GAME_SPEEDS - 1 && percent - game_speeds[i] > game_speeds[i + 1] - percent)
        i++;
    return game_speeds[i];
}

static void read_key(Shortcut *shortcut, const char *value)
{
    bool ctrl = SDL_strncasecmp(value, CTRL, sizeof CTRL - 1) == 0;
    SDL_Scancode key = SDL_GetScancodeFromName(ctrl ? value + sizeof CTRL - 1 : value);

    if (key != SDL_SCANCODE_UNKNOWN && key != SDL_SCANCODE_ESCAPE)
        *shortcut = (Shortcut){ key, ctrl };
}

static void read_setting(const char *name, const char *value)
{
    if (SDL_strcmp(name, "folder") == 0 && SDL_strlen(value) < sizeof settings.folder)
        SDL_strlcpy(settings.folder, value, sizeof settings.folder);
    else if (SDL_strcmp(name, "graphics") == 0)
        settings.graphics = number_of_name(graphics_names, value, settings.graphics);
    else if (SDL_strcmp(name, "sound") == 0)
        settings.sound = number_of_name(sound_names, value, settings.sound);
    else if (SDL_strcmp(name, "volume") == 0)
        settings.volume = in_steps(value, 0, 100, 10, settings.volume);
    else if (SDL_strcmp(name, "display") == 0)
        settings.borderless = number_of_name(display_names, value, settings.borderless);
    else if (SDL_strcmp(name, "mouse_speed") == 0)
        settings.mouse_speed = in_steps(value, SPEED_LEAST, SPEED_MOST, 20, settings.mouse_speed);
    else if (SDL_strcmp(name, "game_speed") == 0)
        settings.game_speed = game_speed_near(value, settings.game_speed);
    else if (SDL_strcmp(name, "skip_copy_protection") == 0)
        settings.skip_question = number_of_name(yes_no, value, settings.skip_question);
    else if (SDL_strcmp(name, "autosave") == 0)
        settings.autosave = number_of_name(yes_no, value, settings.autosave);
    else if (SDL_strcmp(name, "fix_original_bugs") == 0)
        settings.fix_bugs = number_of_name(yes_no, value, settings.fix_bugs);
    else if (SDL_strcmp(name, "smooth_mouse_cursor") == 0)
        settings.smooth_cursor = number_of_name(yes_no, value, settings.smooth_cursor);
    else if (SDL_strcmp(name, "help_texts") == 0)
        settings.help_texts = number_of_name(yes_no, value, settings.help_texts);
    else if (SDL_strcmp(name, "smoother_animations") == 0)
        settings.smoother_animations = number_of_name(yes_no, value, settings.smoother_animations);
    else if (SDL_strcmp(name, "improved_ai") == 0)
        settings.improved_ai = number_of_name(yes_no, value, settings.improved_ai);
    for (int i = 0; i < KEYS; i++)
        if (SDL_strcmp(name, key_names[i]) == 0)
            read_key(&settings.keys[i], value);
    for (int i = 0; i < MOVES; i++)
        if (SDL_strcmp(name, moves[i].name) == 0)
            read_key(&settings.moves[i], value);
}

static bool two_are_the_same(void)
{
    for (int i = 0; i < KEYS; i++)
        for (int j = 0; j < i; j++)
            if (settings.keys[i].key == settings.keys[j].key && settings.keys[i].ctrl == settings.keys[j].ctrl)
                return true;
    return false;
}

static char *path_of_file(void)
{
    char *path;

    return SDL_asprintf(&path, "%scenturion.ini", disk_home()) < 0 ? NULL : path;
}

void settings_load(void)
{
    static const char MARK[] = "\xEF\xBB\xBF";    /* some editors begin a file with it, to say that it is UTF-8 */
    char *path = path_of_file(), *text = path ? SDL_LoadFile(path, NULL) : NULL, *start = text;

    settings = settings_default;
    if (text && SDL_strncmp(text, MARK, sizeof MARK - 1) == 0)
        start += sizeof MARK - 1;
    for (char *line = start, *next; line && *line; line = next) {
        char *value;

        next = line + strcspn(line, "\r\n");
        if (*next)
            *next++ = '\0';
        value = SDL_strchr(line, '=');
        if (value) {
            *value = '\0';
            read_setting(line, value + 1);
        }
    }
    if (two_are_the_same())
        SDL_memcpy(settings.keys, settings_default.keys, sizeof settings.keys);
    SDL_free(text);
    SDL_free(path);
}

/* ---- Writing */

static void add(char **text, const char *name, const char *value)
{
    char *longer;

    if (*text && SDL_asprintf(&longer, "%s%s=%s\n", *text, name, value) >= 0) {
        SDL_free(*text);
        *text = longer;
    }
}

static void add_number(char **text, const char *name, int value)
{
    char digits[16];

    SDL_snprintf(digits, sizeof digits, "%d", value);
    add(text, name, digits);
}

static void add_key(char **text, const char *name, Shortcut key)
{
    char value[64];

    SDL_snprintf(value, sizeof value, "%s%s", key.ctrl ? CTRL : "", SDL_GetScancodeName(key.key));
    add(text, name, value);
}

/* If that does not work, the game has to be told again the next time. */
void settings_save(void)
{
    const Settings *first = &settings_default;
    char *path = path_of_file(), *text = SDL_strdup("");

    if (*settings.folder)
        add(&text, "folder", settings.folder);
    if (settings.graphics != first->graphics)
        add(&text, "graphics", graphics_names[settings.graphics]);
    if (settings.sound != first->sound)
        add(&text, "sound", sound_names[settings.sound]);
    if (settings.volume != first->volume)
        add_number(&text, "volume", settings.volume);
    if (settings.borderless != first->borderless)
        add(&text, "display", display_names[settings.borderless]);
    if (settings.mouse_speed != first->mouse_speed)
        add_number(&text, "mouse_speed", settings.mouse_speed);
    if (settings.game_speed != first->game_speed)
        add_number(&text, "game_speed", settings.game_speed);
    if (settings.skip_question != first->skip_question)
        add(&text, "skip_copy_protection", yes_no[settings.skip_question]);
    if (settings.autosave != first->autosave)
        add(&text, "autosave", yes_no[settings.autosave]);
    if (settings.fix_bugs != first->fix_bugs)
        add(&text, "fix_original_bugs", yes_no[settings.fix_bugs]);
    if (settings.smooth_cursor != first->smooth_cursor)
        add(&text, "smooth_mouse_cursor", yes_no[settings.smooth_cursor]);
    if (settings.help_texts != first->help_texts)
        add(&text, "help_texts", yes_no[settings.help_texts]);
    if (settings.smoother_animations != first->smoother_animations)
        add(&text, "smoother_animations", yes_no[settings.smoother_animations]);
    if (settings.improved_ai != first->improved_ai)
        add(&text, "improved_ai", yes_no[settings.improved_ai]);
    for (int i = 0; i < KEYS; i++)
        if (!shortcut_is(settings.keys[i], first->keys[i]))
            add_key(&text, key_names[i], settings.keys[i]);
    for (int i = 0; i < MOVES; i++)
        if (settings.moves[i].key != SDL_SCANCODE_UNKNOWN)
            add_key(&text, moves[i].name, settings.moves[i]);
    if (path && text)
        SDL_SaveFile(path, text, SDL_strlen(text));
    SDL_free(text);
    SDL_free(path);
}

/* ---- For others */

/* The game reads such words from the left to the right, so those of the player count more. */
char **settings_words(int *count, char *words[])
{
    static char *const graphics_words[GRAPHICS_KINDS] = { NULL, "e", "tandy" };
    static char *const sound_words[SOUND_KINDS] = { NULL, "roland", "tn", "pc" };
    char **all = SDL_calloc((size_t)*count + 3, sizeof *all);
    int n = 0;

    if (!all)
        return words;
    if (*count > 0)
        all[n++] = words[0];
    if (graphics_words[settings.graphics])
        all[n++] = graphics_words[settings.graphics];
    if (sound_words[settings.sound])
        all[n++] = sound_words[settings.sound];
    for (int i = 1; i < *count; i++)
        all[n++] = words[i];
    *count = n;
    return all;
}

/* What is printed on the key of the player's own keyboard */
void shortcut_name(Shortcut shortcut, char *name, size_t size)
{
    const char *key = SDL_GetKeyName(SDL_GetKeyFromScancode(shortcut.key, SDL_KMOD_NONE, false));

    if (shortcut.key == SDL_SCANCODE_RETURN)
        key = "Enter";
    else if (!*key)
        key = SDL_GetScancodeName(shortcut.key);
    SDL_snprintf(name, size, "%s%s", shortcut.ctrl ? CTRL : "", key);
}

bool bugs_are_fixed(void)
{
    return settings.fix_bugs;
}

bool looks_are_fixed(void)
{
    return true;
}

uint16_t player_ticks(uint16_t ticks)
{
    return (uint16_t)((ticks * settings.game_speed + GAME_SPEED_NORMAL / 2) / GAME_SPEED_NORMAL);
}

bool help_is_on(void)
{
    return settings.help_texts;
}

bool animations_are_smooth(void)
{
    return settings.smoother_animations;
}

bool ai_is_improved(void)
{
    return settings.improved_ai;
}

bool autosave_is_on(void)
{
    return settings.autosave;
}

/* The converted game asks this before it shows its question. */
bool question_is_skipped(void)
{
    return settings.skip_question;
}
