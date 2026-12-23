/* The player's copy of the game: where it is, and what to do if it is nowhere. */
#include "pc.h"
#include "../game/game.h"

#include <string.h>

/* What is wrong with a copy, for the player */
static char *problem;

static void problem_set(const char *what, const char *detail, const char *where)
{
    SDL_free(problem);
    if (SDL_asprintf(&problem, "%s%s:\n%s", what, detail, where) < 0)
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

/* The same words as in options_read */
static void look_at_words(int count, char *words[])
{
    for (int i = 1; i < count; i++)
        if (SDL_strcmp(words[i], "e") == 0 || SDL_strcmp(words[i], "tandy") == 0)
            pictures_not_needed = 'M';
        else if (SDL_strcmp(words[i], "m") == 0 || SDL_strcmp(words[i], "v") == 0)
            pictures_not_needed = 'E';
}

static const char *missing_file(void)
{
    for (int i = 0; i < game_file_count; i++)
        if (game_files[i][0] != pictures_not_needed && !disk_has(game_files[i]))
            return game_files[i];
    return NULL;
}

/* If it is good, the game takes its files from there from now on. */
static bool folder_is_good(const char *folder)
{
    const char *missing;

    disk_use_copy(folder);
    if (!disk_has("OVL0.OVL"))
        problem_set("There is no copy of the game in this folder", "", folder);
    else if (!data_load())
        problem_set("The copy of the game in this folder is another version, or it is damaged", "", folder);
    else if ((missing = missing_file()) == NULL)
        return true;
    else if (SDL_strcmp(folder, from_floppies) == 0)
        problem_set("The other floppy disk of the game is needed too, for ", missing, folder);
    else
        problem_set("The copy of the game in this folder is not complete. This file is missing, ", missing, folder);
    return false;
}

/* ---- The folder that the player has chosen the last time */

static const char SETTING[] = "folder=";

static char *remembered_folder(void)            /* for SDL_free; NULL if there is none */
{
    char *path = path_in(disk_home(), "centurion.ini");
    char *text = SDL_LoadFile(path, NULL);
    char *found = text ? SDL_strstr(text, SETTING) : NULL;
    char *folder = found ? found + sizeof SETTING - 1 : NULL;

    if (folder)
        folder[strcspn(folder, "\r\n")] = 0;
    folder = folder && *folder ? SDL_strdup(folder) : NULL;
    SDL_free(text);
    SDL_free(path);
    return folder;
}

/* If that does not work, the player is asked again the next time. */
static void remember_folder(const char *folder)
{
    char *path = path_in(disk_home(), "centurion.ini");
    char *text = NULL;

    if (path && SDL_asprintf(&text, "%s%s\n", SETTING, folder) > 0)
        SDL_SaveFile(path, text, SDL_strlen(text));
    SDL_free(text);
    SDL_free(path);
}

/* ---- Without asking */

static bool look_around(void)
{
    static const char *const ways[] = { "", "original", "..\\original", "..\\..\\original" };  /* from the program */
    const char *program = SDL_GetBasePath();
    char *remembered = remembered_folder();
    bool good = false;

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
    if (!good && remembered)
        good = folder_is_good(remembered);
    if (!good) {
        disk_use_copy(from_floppies);
        good = disk_has("OVL0.OVL") && folder_is_good(from_floppies);
    }
    SDL_free(remembered);
    return good;
}

/* ---- Asking */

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

static void choose(void)
{
    SDL_ShowOpenFolderDialog(choice_made, NULL, ask_window, NULL, false);
    while (!SDL_WaitSemaphoreTimeout(choice.made, 50))
        SDL_PumpEvents();
    SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_MOUSE_WHEEL);         /* they were for that window */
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

static bool choice_is_good(void)
{
    if (!choice.folder)
        return false;
    if (!folder_is_good(choice.folder))
        return images_are_good(choice.folder);
    remember_folder(choice.folder);
    return true;
}

bool copy_find(int count, char *words[])
{
    bool good;

    from_floppies = path_in(disk_home(), "floppies");
    look_at_words(count, words);
    good = look_around();
    choice.made = SDL_CreateSemaphore(0);
    while (!good) {
        if (ask_player(problem) == ANSWER_QUIT)
            return false;
        SDL_free(problem);
        problem = NULL;
        choose();
        good = choice_is_good();
        SDL_free(choice.folder);
    }
    SDL_DestroySemaphore(choice.made);
    ask_close();
    return true;
}
