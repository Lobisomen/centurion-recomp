/* The texts and tables of the game. They are not in this source: they come from the player's copy.
 *
 * The last part of OVL0.OVL is what the original has in its data segment at the start: 64 KB where every variable,
 * table and text has its place. `places` in data.c says which variable here belongs to which place there. Pointers
 * have 2 bytes in that file and 8 here, so the values are converted one by one. Whatever has no variable of its own,
 * such as most texts, stays in a copy of the segment, and pointers lead into it. */
#include "../game/game.h"

static const uint32_t DATA_IN_FILE = 0xB400;   /* the last 0xC410 bytes of it */
enum { DATA_SIZE = 0xC410 };

/* Every address in data.c is right for version 1.00B only, so no other one may be used: this is what its data gives in
 * code_of (FNV-1a). */
static const uint32_t DATA_OF_100B = 0x18246B5B;

static uint8_t segment[0x10000];

char *text_at(uint16_t address)
{
    return (char *)segment + address;
}

static uint16_t number_at(uint16_t address)
{
    return (uint16_t)(segment[address] | segment[(uint16_t)(address + 1)] << 8);
}

/* ---- What a part consists of. The letters are explained at struct place. */

static uint16_t old_size(char kind)
{
    return kind == 'b' ? 1 : kind == 'w' || kind == 'f' ? 4 : 2;
}

static size_t new_size(char kind)
{
    return kind == 'b' ? 1 : kind == 'h' ? 2 : kind == 'w' ? 4 : sizeof(void *);
}

/* Every value begins at a multiple of its own size, as in every C compiler for a PC. */
static size_t next_place(size_t place, char kind)
{
    size_t size = new_size(kind);

    return (place + size - 1) / size * size;
}

static uint16_t old_part_size(const char *part)
{
    uint16_t size = 0;

    while (*part)
        size = (uint16_t)(size + old_size(*part++));
    return size;
}

/* ---- Pointers */

/* What is at an address: one of the variables or a part of it, or else a place in the segment */
static void *find(uint16_t address)
{
    if (address == 0)
        return NULL;
    for (int i = 0; i < place_count; i++) {
        const struct place *p = &places[i];
        uint16_t part = old_part_size(p->part), distance = (uint16_t)(address - p->at);
        size_t inside = 0;

        if (address < p->at || distance >= (uint32_t)part * p->count)
            continue;
        /* If the pointer leads to the middle of a part, find the value there */
        uint16_t left = distance % part;
        for (const char *kind = p->part; ; kind++) {
            inside = next_place(inside, *kind);
            if (left < old_size(*kind))
                return (uint8_t *)p->variable + distance / part * p->size + inside + left;
            left = (uint16_t)(left - old_size(*kind));
            inside += new_size(*kind);
        }
    }
    return segment + address;
}

static void convert(uint8_t *to, uint16_t from, const char *part);

/* Most lists of items have no name: only their menu knows where they are. */
static MenuItem *find_items(uint16_t address, uint8_t count)
{
    static const char item[] = "pbbhhhh";
    uint8_t *found = find(address);
    MenuItem *items;

    if (address == 0 || found != segment + address)
        return (MenuItem *)found;
    items = calloc(count, sizeof *items);
    for (int i = 0; items && i < count; i++)
        convert((uint8_t *)&items[i], (uint16_t)(address + i * old_part_size(item)), item);
    return items;
}

/* ---- All variables */

static void convert(uint8_t *to, uint16_t from, const char *part)
{
    enum { ITEM_COUNT_AFTER = 4 };      /* in a Menu, the number of items comes so many bytes after their place */
    size_t place = 0;

    for (; *part; from = (uint16_t)(from + old_size(*part++))) {
        void *pointer = NULL;

        place = next_place(place, *part);
        switch (*part) {
        case 'b':
        case 'h':
        case 'w':
            memcpy(to + place, segment + from, new_size(*part));
            break;
        case 'p':
            pointer = find(number_at(from));
            memcpy(to + place, &pointer, sizeof pointer);
            break;
        case 't':
            pointer = number_at(from) ? find(number_at(from)) : text_at(0);
            memcpy(to + place, &pointer, sizeof pointer);
            break;
        case 'm':
            pointer = find_items(number_at(from), segment[(uint16_t)(from + ITEM_COUNT_AFTER)]);
            memcpy(to + place, &pointer, sizeof pointer);
            break;
        case 'f':                       /* pictures and screens get their memory later */
            memcpy(to + place, &pointer, sizeof pointer);
            break;
        }
        place += new_size(*part);
    }
}

static uint32_t code_of(const uint8_t data[DATA_SIZE])
{
    uint32_t code = 0x811C9DC5;

    for (const uint8_t *byte = data; byte < data + DATA_SIZE; byte++)
        code = (code ^ *byte) * 0x01000193;
    return code;
}

/* `file` is all of OVL0.OVL. */
bool version_is_right(const uint8_t *file, size_t size)
{
    return size == DATA_IN_FILE + DATA_SIZE && code_of(file + DATA_IN_FILE) == DATA_OF_100B;
}

static bool segment_read(void)
{
    int16_t file;
    uint16_t size;

    if (dos_open("OVL0.OVL", &file) != 0)
        return false;
    dos_seek(file, DATA_IN_FILE);
    if (dos_read(file, segment, DATA_SIZE, &size) != 0)
        size = 0;
    dos_close(file);
    return size == DATA_SIZE && code_of(segment) == DATA_OF_100B;
}

bool data_load(void)
{
    if (!segment_read())
        return false;
    for (int i = 0; i < place_count; i++) {
        const struct place *p = &places[i];

        for (uint16_t part = 0; part < p->count; part++)
            convert((uint8_t *)p->variable + part * p->size, (uint16_t)(p->at + part * old_part_size(p->part)), p->part);
    }
    return true;
}
