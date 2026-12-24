/* DOS and its files. The game knows them only by their short names. They are in two folders: that of the player's copy,
 * which stays as it is, and one for saved games. find.c looks for the first one. */
#include "pc.h"

enum { NO_ERROR, NO_SUCH_FILE = 2, TOO_MANY_FILES = 4, NOT_ALLOWED = 5, NO_MORE_FILES = 18 };
enum { WRITTEN, ORIGINAL, FOLDERS };            /* where to look first */

static char *folders[FOLDERS];

static char *path_of(const char *folder, const char *name)
{
    char *path;

    return SDL_asprintf(&path, "%s/%s", folder, name) < 0 ? NULL : path;
}

/* ---- Names */

/* Nothing else than a name, so that no file outside of the two folders can be meant */
static bool is_short_name(const char *name)
{
    return *name && SDL_strlen(name) < DOS_NAME_SIZE && !SDL_strpbrk(name, ":/\\");
}

/* The number `skip` of the files in a folder that fit the pattern, for SDL_free; NULL if there are not so many. For DOS,
 * small and large letters were the same. */
static char *file_in(const char *folder, const char *pattern, int skip)
{
    int count = 0;
    char **names = SDL_GlobDirectory(folder, pattern, SDL_GLOB_CASEINSENSITIVE, &count);
    char *name = names && skip < count ? SDL_strdup(names[skip]) : NULL;

    SDL_free(names);
    return name;
}

static bool is_in(const char *folder, const char *name)
{
    char *found = file_in(folder, name, 0);

    SDL_free(found);
    return found != NULL;
}

/* ---- The folders */

/* Where the program is: its settings are beside it. */
const char *disk_home(void)
{
    return SDL_GetBasePath() ? SDL_GetBasePath() : "";
}

/* The folder saves there, for the saved games and what comes from floppy disks */
const char *disk_saves(void)
{
    static char *saves;

    if (!saves && SDL_asprintf(&saves, "%ssaves\\", disk_home()) < 0)
        return "";
    SDL_CreateDirectory(saves);
    return saves;
}

static bool can_write_in(const char *folder)
{
    char *path;
    bool good = SDL_asprintf(&path, "%swrite.tmp", folder) >= 0;

    if (good) {
        good = SDL_SaveFile(path, "", 0);
        SDL_RemovePath(path);
        SDL_free(path);
    }
    return good;
}

/* Not if the program is somewhere that only an administrator may write to, such as Program Files */
bool disk_can_write(void)
{
    return can_write_in(disk_home()) && can_write_in(disk_saves());
}

void disk_use_copy(const char *folder)
{
    SDL_free(folders[ORIGINAL]);
    folders[ORIGINAL] = SDL_strdup(folder);
    if (!folders[WRITTEN])
        folders[WRITTEN] = SDL_strdup(disk_saves());
}

const char *disk_copy(void)
{
    return folders[ORIGINAL] ? folders[ORIGINAL] : "";
}

bool disk_has(const char *name)
{
    return is_in(folders[ORIGINAL], name);
}

/* ---- Looking for files */

static char wanted[DOS_NAME_SIZE];
static int folder_now, file_now;

/* A folder, or a file whose name is too long, was nothing that DOS would have found. */
static bool describe(const char *folder, const char *name, FoundFile *found)
{
    char *path = path_of(folder, name);
    SDL_PathInfo info = { 0 };
    bool good = is_short_name(name) && path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;

    SDL_free(path);
    if (good) {
        found->size = (uint32_t)info.size;
        SDL_strlcpy(found->name, name, sizeof found->name);
        SDL_strupr(found->name);
    }
    return good;
}

uint16_t dos_find_next(FoundFile *found)
{
    while (folder_now < FOLDERS) {
        char *name = file_in(folders[folder_now], wanted, file_now++);
        bool good = name && describe(folders[folder_now], name, found)
                    && (folder_now == WRITTEN || !is_in(folders[WRITTEN], name));     /* it was there already */

        if (!name) {
            folder_now++;
            file_now = 0;
        }
        SDL_free(name);
        if (good)
            return NO_ERROR;
    }
    return NO_MORE_FILES;
}

uint16_t dos_find_first(const char *pattern, FoundFile *found)
{
    if (!is_short_name(pattern))
        return NO_SUCH_FILE;
    SDL_strlcpy(wanted, pattern, sizeof wanted);
    folder_now = file_now = 0;
    return dos_find_next(found);
}

/* ---- Open files. The first numbers belonged to the keyboard, the screen and so on. */

enum { FIRST = 5, MOST = 20 };
static SDL_IOStream *files[MOST];

static uint16_t open_as(const char *folder, const char *name, const char *how, int16_t *file)
{
    int16_t number = FIRST;
    char *path;

    while (number < MOST && files[number])
        number++;
    if (number == MOST)
        return TOO_MANY_FILES;
    path = path_of(folder, name);
    files[number] = path ? SDL_IOFromFile(path, how) : NULL;
    SDL_free(path);
    *file = number;
    return files[number] ? NO_ERROR : NOT_ALLOWED;
}

uint16_t dos_open(const char *name, int16_t *file)
{
    if (is_short_name(name))
        for (int i = 0; i < FOLDERS; i++) {
            char *real = file_in(folders[i], name, 0);

            if (real) {
                uint16_t error = open_as(folders[i], real, "rb", file);

                SDL_free(real);
                return error;
            }
        }
    return NO_SUCH_FILE;
}

uint16_t dos_create(const char *name, int16_t *file)
{
    if (!is_short_name(name) || !SDL_CreateDirectory(folders[WRITTEN]))
        return NOT_ALLOWED;
    return open_as(folders[WRITTEN], name, "wb", file);
}

/* Under another name first, so that there is always a whole one, even if the PC stops in the middle. */
bool file_replace(const char *name, const void *content, uint16_t size)
{
    char *path = path_of(folders[WRITTEN], name), *unfinished = path_of(folders[WRITTEN], "UNFINISH.TMP");
    bool good = path && unfinished && SDL_CreateDirectory(folders[WRITTEN]) && SDL_SaveFile(unfinished, content, size)
                && SDL_RenamePath(unfinished, path);

    SDL_free(unfinished);
    SDL_free(path);
    return good;
}

/* DOS says how much there was to read. Less than the program wanted is no error. */
uint16_t dos_read(int16_t file, void *to, uint16_t size, uint16_t *done)
{
    *done = (uint16_t)SDL_ReadIO(files[file], to, size);
    return *done < size && SDL_GetIOStatus(files[file]) == SDL_IO_STATUS_ERROR ? NOT_ALLOWED : NO_ERROR;
}

uint16_t dos_write(int16_t file, const void *from, uint16_t size, uint16_t *done)
{
    *done = (uint16_t)SDL_WriteIO(files[file], from, size);
    return *done < size ? NOT_ALLOWED : NO_ERROR;
}

void dos_seek(int16_t file, uint32_t place)
{
    SDL_SeekIO(files[file], place, SDL_IO_SEEK_SET);
}

uint16_t dos_close(int16_t file)
{
    bool good = SDL_CloseIO(files[file]);

    files[file] = NULL;
    return good ? NO_ERROR : NOT_ALLOWED;
}

/* ---- Drives. The game is on a hard disk, so that it never asks for another floppy disk. */

int16_t drive_current(void)
{
    enum { DRIVE_C = 2 };

    return DRIVE_C;
}

void drive_select(uint8_t drive)
{
    (void)drive;
}

int16_t floppy_drives_count(void)
{
    return 1;
}
