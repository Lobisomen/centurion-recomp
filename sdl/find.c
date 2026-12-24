/* The player's copy of the game: where it is, and what to do if it is nowhere. */
#include "pc.h"
#include "../game/game.h"

#include <string.h>

/* What is wrong with a copy, for the player */
static char *problem;

static void problem_set(const char *what, const char *detail, const char *where)
{
    SDL_free(problem);
    if (SDL_asprintf(&problem, "%s%s\n%s", what, detail, where) < 0)
        problem = NULL;
}

/* A path in a folder whose name ends with \, for SDL_free */
static char *path_in(const char *folder, const char *name)
{
    char *path;

    return SDL_asprintf(&path, "%s%s", folder, name) < 0 ? NULL : path;
}

/* ---- Whether a folder has all that is needed. Files from floppy disks are in one that the program has made. */

static char *from_floppies;
static char pictures_not_needed = 'E';          /* the first letter of their files, see game_files */

static struct {
    int count;
    char **words;
} given, all;                                   /* when the program was started; and with the settings */

/* The same words as in options_read */
static void want_graphics(int graphics)
{
    char **words;

    settings.graphics = graphics;
    if (all.words != given.words)
        SDL_free(all.words);
    all.count = given.count;
    words = all.words = settings_words(&all.count, given.words);
    pictures_not_needed = 'E';
    for (int i = 1; i < all.count; i++)
        if (SDL_strcmp(words[i], "e") == 0 || SDL_strcmp(words[i], "tandy") == 0)
            pictures_not_needed = 'M';
        else if (SDL_strcmp(words[i], "m") == 0 || SDL_strcmp(words[i], "v") == 0)
            pictures_not_needed = 'E';
}

static const char *missing_file(char not_needed)
{
    for (int i = 0; i < game_file_count; i++)
        if (game_files[i][0] != not_needed && !disk_has(game_files[i]))
            return game_files[i];
    return NULL;
}

bool copy_has_graphics(int graphics)
{
    return missing_file(graphics == GRAPHICS_VGA ? 'E' : 'M') == NULL;
}

/* If it is good, the game takes its files from there from now on. */
static bool folder_is_good(const char *folder)
{
    const char *missing;

    disk_use_copy(folder);
    if (!disk_has("OVL0.OVL"))
        problem_set("The game was not found in this folder", "", folder);
    else if (!data_load())
        problem_set("This is a different version of the game, or its files are damaged", "", folder);
    else if ((missing = missing_file(pictures_not_needed)) == NULL)
        return true;
    else if (SDL_strcmp(folder, from_floppies) == 0)
        problem_set("The game's other floppy disk is also needed. It contains ", missing, folder);
    else
        problem_set("The game in this folder is incomplete. Missing file: ", missing, folder);
    return false;
}

/* ---- The window for choosing a folder */

static struct {
    char *folder;                       /* NULL if the player has closed the window */
    SDL_Semaphore *made;
} choice;

/* SDL calls this from another thread. */
static void SDLCALL choice_made(void *nothing, const char *const *folders, int filter)
{
    (void)nothing;
    (void)filter;
    choice.folder = folders && *folders ? SDL_strdup(*folders) : NULL;
    SDL_SignalSemaphore(choice.made);
}

char *folder_choose(SDL_Window *window)
{
    choice.folder = NULL;
    choice.made = SDL_CreateSemaphore(0);
    SDL_ShowOpenFolderDialog(choice_made, NULL, window, NULL, false);
    while (!SDL_WaitSemaphoreTimeout(choice.made, 50))
        SDL_PumpEvents();
    SDL_DestroySemaphore(choice.made);
    SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_MOUSE_WHEEL);         /* they were for that window */
    return choice.folder;
}

static bool is_image(const char *name)
{
    static const char *const kinds[] = { ".img", ".ima", ".vfd", ".flp", ".dsk" };
    const char *kind = SDL_strrchr(name, '.');

    for (size_t i = 0; kind && i < SDL_arraysize(kinds); i++)
        if (SDL_strcasecmp(kind, kinds[i]) == 0)
            return true;
    return false;
}

/* What images_are_good has found so far */
typedef struct {
    bool also_files, good;
} Images;

static SDL_EnumerationResult SDLCALL try_image(void *data, const char *folder, const char *name)
{
    Images *images = data;
    char *path = is_image(name) ? path_in(folder, name) : NULL;     /* SDL puts a \ behind the folder */

    if (path) {
        const char *wrong = floppy_copy(path, from_floppies);

        if (wrong && !images->good && !images->also_files)
            problem_set(wrong, "", path);
        images->good |= !wrong;
    }
    SDL_free(path);
    return SDL_ENUM_CONTINUE;
}

/* Copy the game out of all images of floppy disks in a folder, but not in the folders inside it. Those of other games
 * and versions do no harm. If the game is in the folder without images too, then what is wrong with that is what the
 * player should know. */
static bool images_are_good(const char *folder)
{
    Images images = { .also_files = disk_has("OVL0.OVL") };

    SDL_EnumerateDirectory(folder, try_image, &images);
    return images.good && folder_is_good(from_floppies);
}

static SDL_EnumerationResult SDLCALL look_for_game(void *found, const char *folder, const char *name)
{
    (void)folder;
    *(bool *)found |= is_image(name) || SDL_strcasecmp(name, "OVL0.OVL") == 0;
    return *(bool *)found ? SDL_ENUM_SUCCESS : SDL_ENUM_CONTINUE;
}

/* While the game runs, nothing more can be found out, because that would load the other copy. */
bool folder_may_be_good(const char *folder)
{
    bool found = false;

    SDL_EnumerateDirectory(folder, look_for_game, &found);
    return found;
}

/* ---- Without asking */

/* The folder from the settings. If it has floppy disks, they are only needed once. */
static bool chosen_folder_is_good(void)
{
    if (!*settings.folder)
        return false;
    if (folder_is_good(settings.folder))
        return true;
    if (!images_are_good(settings.folder))
        return false;
    SDL_strlcpy(settings.folder, from_floppies, sizeof settings.folder);
    settings_save();
    return true;
}

/* What the player has chosen comes first. */
static bool look_around(const char *unused)
{
    static const char *const ways[] = { "", "original", "..\\original", "..\\..\\original" };  /* from the program */
    const char *program = SDL_GetBasePath();
    bool good = chosen_folder_is_good();

    (void)unused;
    for (size_t i = 0; program && !good && i < SDL_arraysize(ways); i++) {
        char *folder = path_in(program, ways[i]);

        disk_use_copy(folder);
        good = disk_has("OVL0.OVL") && folder_is_good(folder);
        SDL_free(folder);
    }
    if (!good) {
        disk_use_copy(".");                     /* where the player was when starting the program */
        good = disk_has("OVL0.OVL") && folder_is_good(".");
    }
    if (!good) {
        disk_use_copy(from_floppies);
        good = disk_has("OVL0.OVL") && folder_is_good(from_floppies);
    }
    return good;
}

/* The settings may want pictures that the player's copy does not have. Then the game has those of VGA. */
static bool is_good_for(bool (*is_good)(const char *folder), const char *folder)
{
    const int wanted = settings.graphics;

    if (is_good(folder))
        return true;
    if (wanted == GRAPHICS_VGA)
        return false;
    want_graphics(GRAPHICS_VGA);
    if (is_good(folder))
        return true;
    want_graphics(wanted);
    return false;
}

/* ---- With asking */

static bool choice_is_good(const char *folder)
{
    if (!folder_is_good(folder))
        return images_are_good(folder);
    SDL_strlcpy(settings.folder, folder, sizeof settings.folder);
    settings_save();
    return true;
}

static bool ask(void)
{
    bool good = false;

    while (!good) {
        char *folder;

        if (ask_player(problem) == ANSWER_QUIT)
            return false;
        SDL_free(problem);
        problem = NULL;
        folder = folder_choose(ask_window);
        good = folder && is_good_for(choice_is_good, folder);
        SDL_free(folder);
    }
    ask_close();
    return true;
}

bool copy_find(int *count, char ***words)
{
    bool good;

    from_floppies = path_in(disk_saves(), "floppies");
    given.count = *count;
    given.words = *words;
    want_graphics(settings.graphics);
    good = is_good_for(look_around, NULL) || ask();
    *count = all.count;
    *words = all.words;
    return good;
}
