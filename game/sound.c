#include "game.h"

/* 0:5d44 */
void sound_stop(void)
{
    sound_playing = 0xff;
    sound_silence();
}

/* 0:5d4d - Play a sound, unless it is the one that was started last. It is loaded if necessary. */
void sound_play(uint8_t number)
{
    uint8_t slot;

    sound_load(number);
    if (sound_playing != number)
        for (slot = 0; slot < 4; slot++)
            if (sound_slots[slot].number == number) {
                sound_start(sound_slots[slot].sound);
                sound_playing = number;
            }
}

/* 0:5d97 - Load a sound, if it is not in memory yet. Nothing happens if all slots are in use. */
void sound_load(uint8_t number)
{
    uint8_t slot, found = 0xff;

    for (slot = 0; slot < 4; slot++)
        if (sound_slots[slot].used && sound_slots[slot].number == number) {
            found = slot;
            break;
        }
    if (found == 0xff) {
        for (slot = 0; slot < 4; slot++)
            if (sound_slots[slot].used == 0) {
                found = slot;
                break;
            }
        if (found != 0xff) {
            sound_slots[found].sound = load_file(number);
            if (sound_slots[found].sound) {
                sound_slots[slot].number = number;
                sound_slots[found].used = 0xff;
            }
        }
    }
}

/* 0:5e3e - Free the memory of a sound. After that, any sound can be started again. */
void sound_free(uint8_t number)
{
    uint8_t slot, found = 0xff;

    for (slot = 0; slot < 4; slot++)
        if (sound_slots[slot].used && sound_slots[slot].number == number) {
            found = slot;
            break;
        }
    if (found != 0xff) {
        large_block_free(sound_slots[found].sound);
        sound_slots[found].sound = 0;
        sound_slots[found].used = 0;
        sound_playing = sound_slots[found].number = 0xff;
    }
}

/* 0:5eaa - Load the driver that was chosen when the game was started. */
void sound_driver_load(void)
{
    uint16_t number;
    const uint8_t *file;

    sound_on = 0;
    number = sound_driver_number;
    if (number == 0xff)
        return;
    file = load_file(number);
    if (file && sound_driver_use(number, file, large_block_rest(file))) {
        sound_on = 0xff;
        sound_present = TRUE;
    } else
        sound_present = 0;
}

/* 0:5ed9 - Load a sound or a driver. NULL if that is not possible; sounds need a driver. */
uint8_t *load_file(uint16_t number)
{
    uint8_t *block = 0;
    char name[13];
    Archive archive;
    ArchiveItem item;
    uint32_t size;

    if (sound_present == 0 && number < 17)
        return 0;
    strcpy(name, text_at(sound_files[number].name));
    strcat(name, ".lzw");
    if (archive_open(sound_files[number].archive, &archive)) {
        if (archive_seek(name, &archive, &item) && item.entry->flags & 0x80) {
            archive_read_size(&archive, &size);
            if (size < 65535) {
                item.size = size;
                block = large_block_reserve((uint16_t)(item.size + 15) >> 4);
                if (block)
                    lzss_unpack(archive.file, block, item.entry->size - 4);
            }
        }
        archive_close(&archive);
    }
    return block;
}
