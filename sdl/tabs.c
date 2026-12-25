/* The window for the settings: a box over the picture of the game. The player changes a copy of the settings, and only OK
 * makes it count. */
#include "pc.h"
#include "stone.h"

#include <string.h>

enum { WIDE = 336, HIGH = 206, EDGE = 6, LEFT = 20, RIGHT = WIDE - LEFT, VALUES = 92 };
enum { FIRST_ROW = 40, ROW = 23, BUTTON_HIGH = 15, GAP = 3, LETTERS_DOWN = 4, NOTE = 166, LINE = 11 };
enum { FIRST_CLOSER = 38, CLOSER_ROW = 20, FIRST_CLOSEST = 37, CLOSEST_ROW = 17 };      /* where there are more of them */
enum { BAR_WIDE = 143, BAR_STEPS = 10, STEP_WIDE = 14 };
enum { KEY_WIDE = 62 };

typedef enum { GENERAL, CONTROLS, EXTRAS, TABS, REBIND = TABS, IN_FIGHTS } Page;
static const char *const tab_names[TABS] = { "General", "Controls", "Extras" };

/* What can be clicked */
typedef enum { A_TAB, A_GRAPHICS, A_SOUND, A_VOLUME, A_GAME_SPEED, A_DISPLAY, A_FOLDER, A_SPEED, A_REBIND, A_MOVES, A_FIGHT, A_MOVE, A_SKIP, A_SAVE, A_FIX, A_SMOOTH, A_HELP, A_SMOOTHER, AN_AI,
               A_KEY, A_DEFAULTS, AN_OK, A_CANCEL } Kind;
typedef struct {
    Kind kind;
    int value;                                  /* what it chooses, if there are several of a kind */
    int x, y, wide, high;
} Part;

bool tabs_open;

static SDL_Window *window;
static SDL_Renderer *renderer;
static float corner_x, corner_y;                /* of the box, in its own points */
static Settings draft;
static Shortcut keys_before[KEYS], moves_before[MOVES];
static Fight fight = FIGHT_ARENA;               /* the one on the page for fights */
static Page page;
static const char *problem;                     /* instead of the note, in two lines */
static int waiting;                             /* the key that is about to be chosen; -1 = none */
static Part parts[24];
static int part_count, focus;                   /* the part that the keyboard has chosen; -1 = none */
static bool done;

/* ---- Drawing. This also notes where everything is. */

static void add_part(Kind kind, int value, int x, int y, int wide, int high)
{
    if (part_count == focus)
        stone_fill(x - 1, y - 1, wide + 2, high + 2, WHITE);
    if (part_count < (int)SDL_arraysize(parts))
        parts[part_count++] = (Part){ kind, value, x, y, wide, high };
}

/* Returns where the next one begins */
static int add_button(Kind kind, int value, int x, int y, const char *name, bool chosen)
{
    int wide = font_width(name) + 12;

    add_part(kind, value, x, y, wide, BUTTON_HIGH);
    stone_button(x, y, wide, BUTTON_HIGH, name, chosen);
    return x + wide + GAP;
}

static void add_label(const char *name, int y)
{
    stone_text(name, LEFT, y + LETTERS_DOWN, BLACK);
}

static void add_choice(Kind kind, const char *name, const char *const *choices, int count, int chosen, int y)
{
    int x = VALUES;

    add_label(name, y);
    for (int i = 0; i < count; i++)
        x = add_button(kind, i, x, y, choices[i], i == chosen);
}

static void add_bar(Kind kind, const char *name, int steps, const char *value, int y)
{
    add_label(name, y);
    add_part(kind, 0, VALUES, y, BAR_WIDE, BUTTON_HIGH);
    stone_fill(VALUES, y, BAR_WIDE, BUTTON_HIGH, BLACK);
    stone_fill(VALUES + 1, y + 1, BAR_WIDE - 2, BUTTON_HIGH - 2, DARK);
    for (int i = 0; i < BAR_STEPS; i++)
        stone_fill(VALUES + 2 + i * STEP_WIDE, y + 2, STEP_WIDE - 1, BUTTON_HIGH - 4, i < steps ? RED : DIM);
    stone_text(value, VALUES + BAR_WIDE + 7, y + LETTERS_DOWN, BLACK);
}

static void draw_tabs(void)
{
    enum { TOP = 17, BOTTOM = 32 };
    int x = LEFT + 6;

    stone_fill(LEFT, BOTTOM, RIGHT - LEFT, 1, WHITE);
    for (int i = 0; i < TABS; i++) {
        bool in_front = i == (int)page;
        int wide = font_width(tab_names[i]) + 20, top = in_front ? TOP - 2 : TOP;

        add_part(A_TAB, i, x, top, wide, BOTTOM - top);
        stone_fill(x, top, wide, BOTTOM - top, DARK);
        stone_fill(x + 1, top, wide - 2, 1, WHITE);
        if (in_front)
            stone_fill(x, top + 1, 1, BOTTOM - top - 1, WHITE);
        stone_fill(x + 1, top + 1, wide - 2, BOTTOM - top - !in_front, in_front ? GRAY : FLAT);
        stone_text(tab_names[i], x + 10, in_front ? TOP + 3 : TOP + 4, in_front ? BLACK : WHITE);
        x += wide + 2;
    }
}

static void draw_note(const char *text)
{
    const char *second = strchr(text, '\n') + 1;
    char first[80];

    SDL_strlcpy(first, text, SDL_min(sizeof first, (size_t)(second - text)));
    stone_text(first, LEFT, NOTE, problem ? RED : BLACK);
    stone_text(second, LEFT, NOTE + LINE, problem ? RED : BLACK);
}

/* Without "\folder\.." and a \ at the end. The result is for SDL_free. */
static char *tidy_path(const char *path)
{
    char *own = SDL_strcmp(path, ".") == 0 ? SDL_GetCurrentDirectory() : SDL_strdup(path), *up;

    while (own && (up = SDL_strstr(own, "\\..\\")) != NULL) {
        char *start = up;

        while (start > own && start[-1] != '\\')
            start--;
        if (start == own)
            break;
        SDL_memmove(start, up + 4, SDL_strlen(up + 4) + 1);
    }
    if (own && *own && own[SDL_strlen(own) - 1] == '\\')
        own[SDL_strlen(own) - 1] = '\0';
    return own;
}

static void draw_folder(int y)
{
    static const char CHANGE[] = "Change...";
    int button = RIGHT - font_width(CHANGE) - 12;
    char *path = tidy_path(*draft.folder ? draft.folder : disk_copy()), *shorter = path ? stone_shorten(path, button - VALUES - 6) : NULL;

    add_label("Game folder", y);
    if (shorter)
        stone_text(shorter, VALUES, y + LETTERS_DOWN, BLACK);
    add_button(A_FOLDER, 0, button, y, CHANGE, false);
    SDL_free(shorter);
    SDL_free(path);
}

static int game_speed_step(void)
{
    int i = 0;

    while (i < GAME_SPEEDS - 1 && game_speeds[i] < draft.game_speed)
        i++;
    return i;
}

static void draw_general(void)
{
    static const char *const graphics[] = { "VGA", "EGA", "Tandy" }, *const sounds[] = { "AdLib", "Roland", "Tandy", "PC speaker" },
                      *const displays[] = { "Windowed", "Borderless" };
    char value[16] = "Off", speed[16];

    if (draft.volume)
        SDL_snprintf(value, sizeof value, "%d%%", draft.volume);
    add_choice(A_GRAPHICS, "Graphics", graphics, GRAPHICS_KINDS, draft.graphics, FIRST_CLOSER);
    add_choice(A_SOUND, "Sound", sounds, SOUND_KINDS, draft.sound, FIRST_CLOSER + CLOSER_ROW);
    add_bar(A_VOLUME, "Volume", draft.volume / 10, value, FIRST_CLOSER + 2 * CLOSER_ROW);
    SDL_snprintf(speed, sizeof speed, "%d%%", draft.game_speed);
    add_bar(A_GAME_SPEED, "Game speed", game_speed_step() + 1, speed, FIRST_CLOSER + 3 * CLOSER_ROW);
    add_choice(A_DISPLAY, "Display", displays, 2, draft.borderless, FIRST_CLOSER + 4 * CLOSER_ROW);
    draw_folder(FIRST_CLOSER + 5 * CLOSER_ROW);
    draw_note(problem ? problem : "Graphics, sound and folder\nchange after a restart.");
}

static void draw_controls(void)
{
    char value[16];

    SDL_snprintf(value, sizeof value, "%d%%", draft.mouse_speed);
    add_bar(A_SPEED, "Mouse speed", draft.mouse_speed / SPEED_LEAST, value, FIRST_ROW);
    add_label("Keyboard", FIRST_ROW + ROW);
    add_button(A_REBIND, 0, VALUES, FIRST_ROW + ROW, "Rebind keys...", false);
    add_button(A_MOVES, 0, VALUES, FIRST_ROW + 2 * ROW, "Action bindings...", false);
    draw_note("Unless the speed is 100%, the\ncursor stays in the window.");
}

static void draw_key(Kind kind, int value, const char *name, int x, int y)
{
    char *shorter = stone_shorten(value == waiting ? "Press..." : name, KEY_WIDE - 6);

    add_part(kind, value, x, y, KEY_WIDE, BUTTON_HIGH);
    stone_button(x, y, KEY_WIDE, BUTTON_HIGH, shorter ? shorter : "", value == waiting);
    SDL_free(shorter);
}

static void draw_fights(void)
{
    static const char HEADING[] = "A C T I O N   B I N D I N G S";
    static const char *const names[] = { "Gladiator arena", "Chariot race", "Naval battle" };
    enum { IN_FIRST_COLUMN = 4, FIRST_KEYS = 88, SECOND = 164, FIRST_MOVE = FIRST_ROW + ROW };
    int x = LEFT, count = 0;

    stone_heading(HEADING, (WIDE - font_width(HEADING)) / 2, 18);
    stone_groove(LEFT, 32, RIGHT - LEFT);
    for (int i = FIGHT_ARENA; i < FIGHTS; i++)
        x = add_button(A_FIGHT, i, x, FIRST_ROW, names[i - FIGHT_ARENA], i == (int)fight);
    for (int i = 0; i < MOVES; i++)
        if (moves[i].fight == fight) {
            bool first = count < IN_FIRST_COLUMN;
            int y = FIRST_MOVE + ROW * (first ? count : count - IN_FIRST_COLUMN);
            char name[130];

            move_name(&draft, i, name, sizeof name);
            stone_text(moves[i].label, first ? LEFT : SECOND, y + LETTERS_DOWN, BLACK);
            draw_key(A_MOVE, i, name, first ? FIRST_KEYS : RIGHT - KEY_WIDE, y);
            count++;
        }
    if (fight == FIGHT_RACE) {
        stone_text("The mouse steers too. Click to", SECOND, FIRST_MOVE + 2 * ROW, BLACK);
        stone_text("hit, both buttons to whip.", SECOND, FIRST_MOVE + 2 * ROW + LINE, BLACK);
    }
    if (problem)
        stone_text(problem, SECOND, FIRST_MOVE + 3 * ROW + LETTERS_DOWN, RED);
    add_button(A_DEFAULTS, 0, LEFT, NOTE + 5, "Reset to defaults", false);
}

static void add_switch(Kind kind, const char *name, bool on, int y)
{
    int x = RIGHT - font_width("On") - font_width("Off") - 24 - GAP;

    add_label(name, y);
    x = add_button(kind, true, x, y, "On", on);
    add_button(kind, false, x, y, "Off", !on);
}

static void draw_extras(void)
{
    add_switch(A_SKIP, "Skip copy protection", draft.skip_question, FIRST_CLOSEST);
    add_switch(A_SAVE, "Autosave", draft.autosave, FIRST_CLOSEST + CLOSEST_ROW);
    add_switch(A_FIX, "Fix original bugs", draft.fix_bugs, FIRST_CLOSEST + 2 * CLOSEST_ROW);
    add_switch(A_SMOOTH, "Smooth mouse cursor", draft.smooth_cursor, FIRST_CLOSEST + 3 * CLOSEST_ROW);
    add_switch(A_HELP, "Help texts", draft.help_texts, FIRST_CLOSEST + 4 * CLOSEST_ROW);
    add_switch(A_SMOOTHER, "Smoother animations", draft.smoother_animations, FIRST_CLOSEST + 5 * CLOSEST_ROW);
    add_switch(AN_AI, "Improved AI", draft.improved_ai, FIRST_CLOSEST + 6 * CLOSEST_ROW);
    draw_note("With all of these off, the\ngame plays like the original.");
}

/* The game asks for letters in its menus, and gets them only from keys that do nothing else. */
static bool is_letter(Shortcut shortcut)
{
    return !shortcut.ctrl && shortcut.key >= SDL_SCANCODE_A && shortcut.key <= SDL_SCANCODE_Z;
}

static void draw_rebind(void)
{
    static const char HEADING[] = "R E B I N D   K E Y S";
    static const char *const names[KEYS] = { "Up", "Down", "Left", "Right", "Left click", "Right click", "Sound on/off", "Borderless",
                                             "Settings" };
    enum { IN_FIRST_COLUMN = 4, SECOND = 164 };
    bool letters = false;

    stone_heading(HEADING, (WIDE - font_width(HEADING)) / 2, 18);
    stone_groove(LEFT, 32, RIGHT - LEFT);
    for (int i = 0; i < KEYS; i++) {
        bool first = i < IN_FIRST_COLUMN;
        int x = first ? 70 : RIGHT - KEY_WIDE, y = FIRST_ROW + ROW * (first ? i : i - IN_FIRST_COLUMN);
        char name[64];

        shortcut_name(draft.keys[i], name, sizeof name);
        stone_text(names[i], first ? LEFT : SECOND, y + LETTERS_DOWN, BLACK);
        draw_key(A_KEY, i, name, x, y);
        letters |= is_letter(draft.keys[i]);
    }
    if (letters) {
        stone_text("The letters used here", LEFT, FIRST_ROW + 4 * ROW - 2, RED);
        stone_text("won't work in menus.", LEFT, FIRST_ROW + 4 * ROW - 2 + LINE, RED);
    }
    add_button(A_DEFAULTS, 0, LEFT, NOTE + 5, "Reset to defaults", false);
}

/* As large as fits with whole pixels, but with some of the game around it */
void tabs_draw(void)
{
    int wide = WIDE, high = HIGH, x = RIGHT - font_width("OK") - font_width("Cancel") - 24 - GAP;
    float fits, scale;

    SDL_SetRenderScale(renderer, 1, 1);
    SDL_GetCurrentRenderOutputSize(renderer, &wide, &high);
    window_draw_behind(wide, high);
    fits = SDL_min((float)wide / (WIDE - 2 * EDGE), (float)high / (HIGH - 2 * EDGE));
    scale = fits < 1 ? fits : SDL_floorf(SDL_max(1, fits * 0.75f));
    corner_x = SDL_floorf(((float)wide - WIDE * scale) / 2) / scale;
    corner_y = SDL_floorf(((float)high - HIGH * scale) / 2) / scale;
    SDL_SetRenderScale(renderer, scale, scale);
    stone_begin(renderer, corner_x, corner_y);
    part_count = 0;
    stone_box(EDGE, EDGE, WIDE - 2 * EDGE, HIGH - 2 * EDGE);
    if (page < TABS)
        draw_tabs();
    stone_groove(LEFT, 157, RIGHT - LEFT);
    if (page == GENERAL)
        draw_general();
    else if (page == CONTROLS)
        draw_controls();
    else if (page == EXTRAS)
        draw_extras();
    else if (page == REBIND)
        draw_rebind();
    else
        draw_fights();
    x = add_button(AN_OK, 0, x, NOTE + 5, "OK", true);
    add_button(A_CANCEL, 0, x, NOTE + 5, "Cancel", false);
}

/* ---- What the player does */

static void go_to(Page next)
{
    page = next;
    waiting = -1;
    problem = NULL;
    if (focus >= 0)
        focus = 0;
}

static void choose_folder(void)
{
    char *folder = folder_choose(window);

    if (folder && folder_may_be_good(folder) && SDL_strlen(folder) < sizeof draft.folder)
        SDL_strlcpy(draft.folder, folder, sizeof draft.folder);
    else if (folder)
        problem = "The game was not found\nin that folder.";
    SDL_free(folder);
}

/* If the player has chosen another folder than the game has now, nobody knows yet what is in it. */
static void choose_graphics(int graphics)
{
    bool same_folder = !*draft.folder || SDL_strcmp(draft.folder, disk_copy()) == 0;

    if (same_folder && !copy_has_graphics(graphics))
        problem = "Your copy of the game does\nnot have these graphics.";
    else
        draft.graphics = graphics;
}

static void finish(bool good)
{
    if (page >= TABS) {
        if (!good && page == REBIND)
            SDL_memcpy(draft.keys, keys_before, sizeof draft.keys);
        else if (!good)
            SDL_memcpy(draft.moves, moves_before, sizeof draft.moves);
        go_to(CONTROLS);
        return;
    }
    if (good) {
        settings = draft;
        settings_save();
    }
    done = true;
}

static void set_volume(int percent)
{
    draft.volume = SDL_clamp(percent, 0, 100);
    sound_volume(draft.volume);                 /* so that the player hears it */
}

static void set_speed(int percent)
{
    draft.mouse_speed = SDL_clamp(percent, SPEED_LEAST, SPEED_MOST);
}

static void set_game_speed(int step)
{
    draft.game_speed = game_speeds[SDL_clamp(step, 0, GAME_SPEEDS - 1)];
}

static void use(const Part *part)
{
    problem = NULL;
    waiting = -1;
    switch (part->kind) {
    case A_TAB:
        go_to((Page)part->value);
        if (focus >= 0)
            focus = part->value;
        break;
    case A_GRAPHICS:
        choose_graphics(part->value);
        break;
    case A_SOUND:
        draft.sound = part->value;
        break;
    case A_DISPLAY:
        draft.borderless = part->value;
        break;
    case A_FOLDER:
        choose_folder();
        break;
    case A_REBIND:
        SDL_memcpy(keys_before, draft.keys, sizeof keys_before);
        go_to(REBIND);
        break;
    case A_SKIP:
        draft.skip_question = part->value;
        break;
    case A_SAVE:
        draft.autosave = part->value;
        break;
    case A_FIX:
        draft.fix_bugs = part->value;
        break;
    case A_SMOOTH:
        draft.smooth_cursor = part->value;
        break;
    case A_HELP:
        draft.help_texts = part->value;
        break;
    case A_SMOOTHER:
        draft.smoother_animations = part->value;
        break;
    case AN_AI:
        draft.improved_ai = part->value;
        break;
    case A_FIGHT:
        fight = (Fight)part->value;
        break;
    case A_KEY:
    case A_MOVE:
        waiting = part->value;
        break;
    case A_MOVES:
        SDL_memcpy(moves_before, draft.moves, sizeof moves_before);
        go_to(IN_FIGHTS);
        break;
    case A_DEFAULTS:
        if (page == REBIND)
            SDL_memcpy(draft.keys, settings_default.keys, sizeof draft.keys);
        else
            for (int i = 0; i < MOVES; i++)
                if (moves[i].fight == fight)
                    SDL_zero(draft.moves[i]);
        break;
    case AN_OK:
    case A_CANCEL:
        finish(part->kind == AN_OK);
        break;
    case A_VOLUME:                              /* the bars; see drag */
    case A_GAME_SPEED:
    case A_SPEED:
        break;
    }
}

/* A bar follows the mouse. Its left end is 0. */
static void drag(const Part *bar, float x)
{
    int step = (int)SDL_floorf((x - (float)bar->x - 2) / STEP_WIDE) + 1;

    if (x < (float)bar->x + 5)
        step = 0;
    step = SDL_clamp(step, 0, BAR_STEPS);
    if (bar->kind == A_VOLUME)
        set_volume(10 * step);
    else if (bar->kind == A_GAME_SPEED)
        set_game_speed(step - 1);
    else
        set_speed(SPEED_LEAST * step);
}

static bool is_bar(const Part *part)
{
    return part->kind == A_VOLUME || part->kind == A_GAME_SPEED || part->kind == A_SPEED;
}

static const Part *part_at(float x, float y)
{
    for (int i = 0; i < part_count; i++)
        if (x >= (float)parts[i].x && x < (float)(parts[i].x + parts[i].wide) && y >= (float)parts[i].y
            && y < (float)(parts[i].y + parts[i].high))
            return &parts[i];
    return NULL;
}

/* Whether settings_save can write it down */
static bool has_name(SDL_Scancode key)
{
    return key != SDL_SCANCODE_UNKNOWN && SDL_GetScancodeFromName(SDL_GetScancodeName(key)) == key;
}

static void rebind_key(Shortcut wanted)
{
    for (int i = 0; i < KEYS; i++)
        if (shortcut_is(draft.keys[i], wanted))
            draft.keys[i] = draft.keys[waiting];
    draft.keys[waiting] = wanted;
}

/* A move that gets its usual key back has none of its own. */
static void set_move(int move, Shortcut wanted)
{
    draft.moves[move] = shortcut_is(wanted, move_usual_key(&draft, move)) ? (Shortcut){ SDL_SCANCODE_UNKNOWN, false } : wanted;
}

static void rebind_move(Shortcut wanted)
{
    const Shortcut before = move_key(&draft, waiting);
    int other = -1;

    for (int i = 0; i < MOVES; i++)
        if (i != waiting && moves[i].fight == fight && shortcut_is(move_key(&draft, i), wanted))
            other = i;
    if (shortcut_is(wanted, draft.keys[KEY_SOUND]) || shortcut_is(wanted, draft.keys[KEY_BORDERLESS])
        || shortcut_is(wanted, draft.keys[KEY_SETTINGS]) || (other >= 0 && before.key == SDL_SCANCODE_UNKNOWN)) {
        problem = "That key is already in use.";        /* and there is no other one to change places with */
        return;
    }
    if (other >= 0)
        set_move(other, before);
    set_move(waiting, wanted);
}

/* If the key does something else already, the two change places. */
static void rebind(const SDL_KeyboardEvent *key)
{
    const Shortcut wanted = { key->scancode, (key->mod & SDL_KMOD_CTRL) != 0 };

    if (key->scancode >= SDL_SCANCODE_LCTRL && key->scancode <= SDL_SCANCODE_RGUI)
        return;                                 /* Ctrl, Shift and so on: there is more to come */
    if (!has_name(key->scancode))
        return;
    if (key->scancode != SDL_SCANCODE_ESCAPE && !(key->mod & SDL_KMOD_ALT)) {
        if (page == REBIND)
            rebind_key(wanted);
        else
            rebind_move(wanted);
    }
    waiting = -1;
}

static void move_focus(int step)
{
    if (focus < 0)
        focus = page >= TABS ? 0 : (int)page;
    else
        focus = (focus + step + part_count) % part_count;
}

static void key_pressed(const SDL_KeyboardEvent *key)
{
    const Part *part = focus >= 0 && focus < part_count ? &parts[focus] : NULL;
    int side = key->scancode == SDL_SCANCODE_RIGHT ? 1 : -1;

    if (waiting >= 0) {
        if (!key->repeat)
            rebind(key);
        return;
    }
    switch (key->scancode) {
    case SDL_SCANCODE_ESCAPE:
        finish(false);
        break;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RIGHT:
        if (part && part->kind == A_VOLUME)
            set_volume(draft.volume + 10 * side);
        else if (part && part->kind == A_SPEED)
            set_speed(draft.mouse_speed + SPEED_LEAST * side);
        else if (part && part->kind == A_GAME_SPEED)
            set_game_speed(game_speed_step() + side);
        else
            move_focus(side);
        break;
    case SDL_SCANCODE_UP:
        move_focus(-1);
        break;
    case SDL_SCANCODE_DOWN:
        move_focus(1);
        break;
    case SDL_SCANCODE_TAB:
        move_focus(key->mod & SDL_KMOD_SHIFT ? -1 : 1);
        break;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
        if (part && !key->repeat)
            use(part);
        break;
    default:
        if (key->scancode == settings.keys[KEY_SETTINGS].key && !key->repeat && page < TABS)
            finish(false);
        break;
    }
}

void tabs_run(SDL_Window *in_window, SDL_Renderer *with)
{
    Part below = { .kind = A_CANCEL };          /* the mouse when its button went down */
    bool button_down = false, leaves = false;
    SDL_Event event;

    window = in_window;
    renderer = with;
    draft = settings;
    focus = -1;
    done = false;
    go_to(GENERAL);
    tabs_open = true;
    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    while (!done) {
        const Part *part;

        tabs_draw();
        SDL_RenderPresent(renderer);
        if (!SDL_WaitEvent(&event))
            break;
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            key_pressed(&event.key);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            part = event.button.button == SDL_BUTTON_LEFT ? part_at(event.button.x - corner_x, event.button.y - corner_y) : NULL;
            focus = -1;
            waiting = -1;
            button_down = part != NULL;
            if (part)
                below = *part;
            if (part && is_bar(part))
                drag(part, event.button.x - corner_x);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (button_down && is_bar(&below))
                drag(&below, event.motion.x - corner_x);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            part = part_at(event.button.x - corner_x, event.button.y - corner_y);
            if (button_down && part && part->kind == below.kind && part->value == below.value)
                use(&below);
            button_down = false;
            break;
        case SDL_EVENT_RENDER_DEVICE_RESET:
            window_rebuild();
            break;
        case SDL_EVENT_QUIT:
            leaves = done = true;
            break;
        }
    }
    tabs_open = false;
    SDL_SetRenderScale(renderer, 1, 1);
    sound_volume(settings.volume);              /* if the player has given up */
    if (leaves)
        SDL_PushEvent(&event);                  /* now the game asks whether that is meant */
}
