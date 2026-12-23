#include "game.h"

/* 0:0f0a - Unpack an entry to a place that is large enough. Nothing happens if it is not packed, or
 * has exactly 64 KB, which is too much for one segment. */
int16_t archive_load_to(char *name, Archive *archive, uint8_t *to)
{
    uint32_t size;
    ArchiveItem item;

    if (archive_seek(name, archive, &item)) {
        if (item.entry->flags & 0x80) {
            archive_read_size(archive, &size);
            if (size != 65536) {
                item.size = size;
                lzss_unpack(archive->file, to, item.entry->size - 4);
            }
        }
        return -1;
    }
    return 0;
}

/* 0:0f79 - Open one of the game's archives. If that fails, the player is told. Memory and files
 * that were in use by then are not given back. */
int16_t archive_open(uint16_t number, Archive *archive)
{
    char name[13];
    FoundFile info;
    uint32_t signature;
    char *title;
    ArchiveEntry *entries;
    int16_t file, found, opened, disks;
    uint16_t size, done = 0;

    found = opened = disks = 0;
    if (graphics_display == 2)
        disks = 1;
    strncpy(name, title = archive_names[number], 8);
    name[8] = 0;
    strcat(name, ".DIR");
    while (found == 0) {
        if (dos_find_first(name, &info) == 0)
            found = -1;
        else if (runs_from_floppy && two_floppy_drives) {
            drive_select(drive_current() ^ 1);
            if (dos_find_first(name, &info) == 0)
                found = -1;
        }
        if (found == 0) {
            if (runs_from_floppy) {
                strcpy(file_buffer, "Please Insert ");
                strcat(file_buffer, disk_names[archive_disks[number][disks]]);
                strcat(file_buffer, " Disk\n Into Drive A: or B:");
                message_show(file_buffer);
            } else {
                message_show("Exiting Program\nCannot Find Data File");
                game_quit(4);
            }
        }
    }
    if (dos_find_first(name, &info) == 0) {
        size = min((uint16_t)info.size, 2560);
        entries = archive->entries = heap_reserve(size);
        if (entries == 0)
            message_show_about(title, ":No Data Memory");
        else {
            archive->size = size;
            if (dos_open(name, &file) == 0) {
                dos_read(file, entries, size, &done);
                dos_close(file);
                strncpy(name, title, 8);
                name[8] = 0;
                strcat(name, ".DAT");
                if (dos_open(name, &file) == 0) {
                    archive->file = file;
                    dos_read(file, &signature, 4, &done);
                    if (signature == archive_signature)
                        opened = -1;
                }
            }
        }
    }
    if (opened != -1)
        message_show_about(title, ":OpenConcat Failed");
    return opened;
}

/* 0:1170 - Read the number in front of packed data: its size after unpacking. It is 0 if the file
 * ends there. */
void archive_read_size(Archive *archive, uint32_t *size)
{
    uint16_t done;

    dos_read(archive->file, size, 4, &done);
    if (done != 4)
        *size = 0;
}

/* 0:11a7 */
void archive_close(Archive *archive)
{
    dos_close(archive->file);
    heap_free(archive->entries);
}

/* 0:11c2 - Load an entry, packed or not, into new memory. */
int16_t archive_load(char *name, Archive *archive, ArchiveItem *item)
{
    uint32_t size;
    uint16_t count;

    if (archive_seek(name, archive, item) == 0)
        return 0;
    if (item->entry->flags & 0x80) {
        archive_read_size(archive, &size);
        item->size = size;
        item->data = heap_reserve(item->size);
        if (item->data == 0) {
            message_show_about(name, no_data_memory_text);
            return 0;
        }
        count = item->entry->size - 4;
        lzss_unpack(archive->file, item->data, count);
    } else {
        item->size = item->entry->size;
        item->data = heap_reserve(item->size);
        if (item->data == 0) {
            message_show_about(name, no_data_memory_text);
            return 0;
        }
        dos_read(archive->file, item->data, item->size, &count);
    }
    return -1;
}

/* 0:18c0 - Find an entry and go to its contents in the .DAT file. If it is not there, the player is
 * told and the result is NULL. */
ArchiveEntry *archive_seek(char *name, Archive *archive, ArchiveItem *item)
{
    ArchiveEntry *entry;
    int16_t last;

    entry = archive->entries;
    last = (uint16_t)archive->size / sizeof(ArchiveEntry) - 1;
    if (archive == 0)
        return 0;
    entry = archive_find(name, entry, 0, last);
    if (entry) {
        dos_seek(archive->file, entry->offset);
        item->entry = entry;
    } else
        message_show_about(name, ":not found");
    return entry;
}

/* 0:1930 - Find an entry between two positions in the sorted list; NULL if it is not there. For a
 * name that sorts before the first entry the original continues with position 65535 and searches
 * unrelated memory; this ends. */
ArchiveEntry *archive_find(char *name, ArchiveEntry *entries, uint16_t first, uint16_t last)
{
    ArchiveEntry *entry;
    int16_t middle, order;

    do {
        middle = (uint16_t)(first + last) / 2;
        entry = &entries[middle];
        order = text_compare(name, entry->name);
        if (order < 0 && middle == 0)
            return 0;
        if (order < 0)
            last = middle - 1;
        else
            first = middle + 1;
    } while (order && first <= last);
    if (order)
        entry = 0;
    return entry;
}

/* 0:198d */
void archive_item_free(ArchiveItem *item)
{
    heap_free(item->data);
}
