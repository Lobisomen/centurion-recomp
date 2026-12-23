/* Images of floppy disks. The files of the game are copied out of them into a folder, where it finds them like any
 * others. An image is a file from anywhere, so nothing that it says about itself is trusted. */
#include "pc.h"
#include "../game/game.h"

/* Those with M are the pictures for VGA, those with E for EGA and Tandy. Each floppy disk of the game has one kind of
 * them, and all the other files. */
const char *const game_files[] = {
    "OVL0.OVL", "BATL.DAT", "BATL.DIR", "CENT.DAT", "CENT.DIR", "NAVL.DAT", "NAVL.DIR",
    "MGLAD.DAT", "MGLAD.DIR", "MINIT.DAT", "MINIT.DIR", "MMAP.DAT", "MMAP.DIR",
    "MNAVAL.DAT", "MNAVAL.DIR", "MNEGO.DAT", "MNEGO.DIR", "MRACE.DAT", "MRACE.DIR",
    "EGLAD.DAT", "EGLAD.DIR", "EINIT.DAT", "EINIT.DIR", "EMAP.DAT", "EMAP.DIR",
    "ENAVAL.DAT", "ENAVAL.DIR", "ENEGO.DAT", "ENEGO.DIR", "ERACE.DAT", "ERACE.DIR"
};
const int game_file_count = SDL_arraysize(game_files);

enum { SECTOR = 512, ENTRY = 32, LARGEST = 2880 * 1024 };

typedef struct {
    uint8_t *bytes;
    size_t size;
    size_t fat, names, data;            /* where these parts begin: which cluster follows on which, the list of files,
                                         * the clusters */
    size_t cluster;                     /* the size of one */
} Floppy;

static uint16_t half_at(const Floppy *floppy, size_t place)
{
    return place + 2 <= floppy->size ? (uint16_t)(floppy->bytes[place] | floppy->bytes[place + 1] << 8) : 0;
}

static bool floppy_open(const char *image, Floppy *floppy)
{
    SDL_PathInfo info;

    *floppy = (Floppy){ 0 };
    if (!SDL_GetPathInfo(image, &info) || info.size < SECTOR || info.size > LARGEST)
        return false;
    floppy->bytes = SDL_LoadFile(image, &floppy->size);
    if (!floppy->bytes || floppy->size < SECTOR)
        return false;
    floppy->cluster = (size_t)floppy->bytes[13] * SECTOR;
    floppy->fat = (size_t)half_at(floppy, 14) * SECTOR;
    floppy->names = floppy->fat + (size_t)floppy->bytes[16] * half_at(floppy, 22) * SECTOR;
    floppy->data = floppy->names + (size_t)half_at(floppy, 17) * ENTRY;
    return half_at(floppy, 11) == SECTOR && floppy->cluster && floppy->fat && floppy->data < floppy->size;
}

/* Every cluster has 12 bits. */
static uint16_t cluster_after(const Floppy *floppy, uint16_t cluster)
{
    uint16_t both = half_at(floppy, floppy->fat + cluster * 3u / 2);

    return cluster % 2 ? both >> 4 : both & 0xFFF;
}

/* A file, for SDL_free; NULL if it is not there or damaged */
static uint8_t *floppy_file(const Floppy *floppy, const char *name, size_t *size)
{
    enum { NO_FILE = 0x18 };                    /* a folder or the name of the disk */
    char spread[12];                            /* "MMAP.DAT" is "MMAP    DAT" there */
    const char *kind = SDL_strchr(name, '.') + 1;
    uint8_t *file = NULL;

    SDL_snprintf(spread, sizeof spread, "%-8.*s%-3s", (int)(kind - name - 1), name, kind);
    for (size_t at = floppy->names; at < floppy->data; at += ENTRY) {
        const uint8_t *entry = floppy->bytes + at;
        uint16_t cluster = half_at(floppy, at + 26);

        if (SDL_memcmp(entry, spread, 11) != 0 || entry[11] & NO_FILE)
            continue;
        *size = half_at(floppy, at + 28) | (size_t)half_at(floppy, at + 30) << 16;
        file = *size && *size <= floppy->size ? SDL_malloc(*size) : NULL;
        for (size_t done = 0; file && done < *size; done += floppy->cluster) {
            size_t place = floppy->data + (cluster - (size_t)2) * floppy->cluster;
            size_t part = SDL_min(*size - done, floppy->cluster);

            if (cluster < 2 || place + part > floppy->size) {
                SDL_free(file);
                return NULL;
            }
            SDL_memcpy(file + done, floppy->bytes + place, part);
            cluster = cluster_after(floppy, cluster);
        }
        break;
    }
    return file;
}

static bool file_copy(const Floppy *floppy, const char *name, const char *folder)
{
    size_t size;
    char *path = NULL;
    uint8_t *file = floppy_file(floppy, name, &size);
    bool good = !file;                          /* no floppy disk has all of them */

    if (file && SDL_asprintf(&path, "%s\\%s", folder, name) > 0) {
        good = SDL_SaveFile(path, file, size);
        if (!good)
            SDL_RemovePath(path);               /* not half a file */
    }
    SDL_free(path);
    SDL_free(file);
    return good;
}

/* Copy what there is of the game; returns what is wrong, or NULL. */
const char *floppy_copy(const char *image, const char *folder)
{
    const char *problem = "This is not an image of a floppy disk of the game";
    Floppy floppy;
    size_t size;
    uint8_t *program = floppy_open(image, &floppy) ? floppy_file(&floppy, "OVL0.OVL", &size) : NULL;

    if (program && !version_is_right(program, size))
        problem = "This floppy disk has another version of the game";
    else if (program) {
        problem = SDL_CreateDirectory(folder) ? NULL : "There is no place for the files of this floppy disk";
        for (int i = 0; !problem && i < game_file_count; i++)
            if (!file_copy(&floppy, game_files[i], folder))
                problem = "There is no place for the files of this floppy disk";
    }
    SDL_free(program);
    SDL_free(floppy.bytes);
    return problem;
}
