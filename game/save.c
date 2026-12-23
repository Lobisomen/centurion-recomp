#include "game.h"

/* What a saved game consists of, in this order. All of it looks the same as in the memory of the original, so both
 * programs can read the files of the other one. */
static const struct {
    void *at;
    uint16_t size;
} saved_parts[] = {
    { save_signature, 4 }, { save_description, 48 }, { &difficulty, 4 }, { provinces, 864 }, { legions, 240 }, { fleets, 72 },
    { invaders, 196 }, { gladiators, 100 }, { &rank, 1 }, { &reputation, 1 }, { &treasury, 2 }, { &prestige, 2 },
    { &turn_number, 2 }, { &rival_level, 1 }, { &last_show_turn, 2 }, { &last_race_turn, 2 }, { &amphitheatre_built, 2 },
    { commanders, 144 }, { race_odds, 3 }, { &campaign_totals, 28 }, { &campaign_counts, 16 }, { games_chance, 2 },
    { &games_province, 1 }, { games_wanted, 4 }, { &usual_tribute, 1 }, { event_happened, 38 }
};
enum { SAVED_PART_COUNT = sizeof saved_parts / sizeof *saved_parts, SAVE_SIZE = 1780 };
_Static_assert(sizeof file_buffer >= SAVE_SIZE, "a saved game must fit");

/* 0:7552 - Start a new campaign. If the file for it cannot be loaded, the old one goes on. The same
 * happens here if there is no memory, when the original loads the file over its own data. */
void game_start_over(void)
{
    int16_t loaded = 0;
    uint16_t size;
    uint8_t *block;
    Archive archive;

    size = save_gather();
    if (archive_open(3, &archive)) {
        block = heap_reserve_cleared(size + 1, 1);
        if (archive_load_to("newgame.lzw", &archive, block))
            loaded = -1;
        archive_close(&archive);
        if (loaded) {
            memcpy(file_buffer, block, size);
            save_scatter();
        }
        heap_free(block);
    }
}

/* 0:75c7 - Copy everything that is saved into one buffer; returns SAVE_SIZE. */
uint16_t save_gather(void)
{
    uint16_t total = 0, number;

    for (number = 0; number < SAVED_PART_COUNT; number++) {
        memcpy(file_buffer + total, saved_parts[number].at, saved_parts[number].size);
        total += saved_parts[number].size;
    }
    return total;
}

/* 0:760c - The opposite of save_gather. */
uint16_t save_scatter(void)
{
    uint16_t total = 0, number;

    for (number = 0; number < SAVED_PART_COUNT; number++) {
        memcpy(saved_parts[number].at, file_buffer + total, saved_parts[number].size);
        total += saved_parts[number].size;
    }
    return total;
}

/* 0:79ba - List the first files that match a pattern, sorted by name. Returns the number of the
 * last one: 0 for a single file, and also if there is none. */
uint16_t save_files_find(char *pattern)
{
    uint16_t last, first, second;
    char name[13];
    FoundFile found;

    last = 0;
    if (dos_find_first(pattern, &found) == 0) {
        strcpy(save_file_names[0], found.name);
        while (dos_find_next(&found) == 0) {
            last++;
            if (last >= 9) {
                last = 8;
                break;
            }
            strcpy(save_file_names[last], found.name);
        }
        for (first = 0; first <= last; first++)
            for (second = first; second <= last; second++)
                if (strcmp(save_file_names[first], save_file_names[second]) > 0) {
                    strcpy(name, save_file_names[first]);
                    strcpy(save_file_names[first], save_file_names[second]);
                    strcpy(save_file_names[second], name);
                }
    }
    return last;
}

/* 0:7a78 - Read the descriptions of the files found. Files of another version of the game are left
 * out. The original wants to clear all descriptions first, but uses the wrong variable and clears
 * the same one 9 times. Here all of them are cleared. */
void save_slots_describe(int16_t last)
{
    int16_t number, slot, file;
    uint16_t done;

    number = 0;
    while (number < 9) {
        strcpy(save_slot_descriptions[number], "");
        number++;
    }
    for (number = 0; number <= last; number++)
        if (dos_open(save_file_names[number], &file) == 0) {
            if (dos_read(file, save_found_signature, 4, &done) == 0 && strcmp(save_signature, save_found_signature) == 0) {
                slot = save_file_names[number][0] - '0';
                if (slot >= 0 && slot < 9 && dos_read(file, save_slot_descriptions[slot], 48, &done))
                    strcpy(save_slot_descriptions[slot], "");
            }
            dos_close(file);
        }
}
