#include "game.h"

/* 0:1271 */
int16_t picture_load(char *name, Archive *archive, Sprite *sprite)
{
    enum { PIXELS_START = 2 };          /* so far into their block */
    uint16_t units, done;
    uint8_t *block;
    uint32_t size;
    ArchiveItem item;

    if (archive_seek(name, archive, &item) == 0)
        return 0;
    dos_read(archive->file, sprite, 10, &done);
    if (item.entry->flags & 0x80) {
        archive_read_size(archive, &size);
        item.size = size;
    } else
        item.size = item.entry->size - 10;
    if (graphics_display == 4) {
        units = (uint16_t)(sprite->height * ((uint16_t)(sprite->width + 7) >> 3) * 5 + 17) >> 4;
        sprite->pixels = large_block_reserve(units);
        if (sprite->pixels == 0) {
            message_show_about(name, no_dos_memory_text);
            return 0;
        }
        sprite->pixels += PIXELS_START;
    }
    block = large_block_reserve((uint16_t)(item.size + 17) >> 4);
    if (block == 0) {
        message_show_about(name, no_dos_memory_text);
        if (graphics_display == 4)
            picture_free(sprite);
        return 0;
    }
    block += PIXELS_START;
    if (graphics_display != 4)
        sprite->pixels = block;
    if (item.entry->flags & 0x80) {
        done = item.entry->size - 14;
        lzss_unpack(archive->file, block, done);
    } else
        dos_read(archive->file, block, item.size, &done);
    if (graphics_display == 4) {
        picture_to_planes(sprite, block);
        large_block_free(block);
    }
    return -1;
}

/* 0:13a6 - Load a background, if it is not still there from the last time. */
int16_t background_load(uint16_t number, Archive *archive)
{
    uint16_t other;
    int16_t loaded;

    if (background_files[number].loaded)
        return -1;
    loaded = read_background(number, archive);
    if (graphics_display != 4)
        for (other = 0; other < 5; other++)
            if (other != number)
                background_files[other].loaded = 0;
    return loaded;
}

/* 0:13f6 - A picture has two pixels per byte. A Tandy needs it like that. For VGA, a background
 * needs one byte for each pixel: the original reads the picture into the second half of the memory,
 * one byte too early, and expands it from there. */
int16_t read_background(uint16_t number, Archive *archive)
{
    uint16_t result = 0, other, last, done;
    Surface *surface;
    uint8_t *block, *place;
    uint32_t size;
    ArchiveItem item;
    Sprite picture;

    other = number;
    do {
        last = other;
        other = background_files[last].memory_chain;
        background_files[last].memory_chain = number;
        background_files[last].loaded = 0;
    } while (last != other);
    if (archive_seek(text_at(background_files[number].name), archive, &item)) {
        surface = background_files[number].surface;
        dos_read(archive->file, &picture, 10, &done);
        if (item.entry->flags & 0x80) {
            archive_read_size(archive, &size);
            item.size = size;
        } else
            item.size = item.entry->size - 10;
        surface->row_bytes = picture.row_bytes;
        surface->height = picture.height;
        result = item.size;
        if (graphics_display == 4)
            surface->row_bytes >>= 2;
        if (graphics_display == 2) {
            surface->row_bytes <<= 1;
            result = item.size << 1;
        }
        result = (uint16_t)(result + 15) >> 4;
        if (number == last && graphics_display == 4)
            block = large_block_reserve(result);
        else
            block = background_memory;
        if (block == 0) {
            message_show_about(text_at(background_files[number].name), no_dos_memory_text);
            return 0;
        }
        surface->pixels = place = block;
        if (graphics_display == 2) {
            place += item.size - 1;
            picture.pixels = place;
        }
        if (item.entry->flags & 0x80) {
            done = item.entry->size - 14;
            lzss_unpack(archive->file, place, done);
        } else
            dos_read(archive->file, place, item.size, &done);
        if (graphics_display == 2)
            picture_expand(&picture, surface);
        if (graphics_display == 4) {
            picture.pixels = large_block_reserve((uint16_t)((picture.height * ((uint16_t)(picture.width + 7) >> 3) + 3) * 5) >> 4);
            if (picture.pixels == 0) {
                message_show_about(text_at(background_files[number].name), no_dos_memory_text);
                large_block_free(block);
                return 0;
            }
            ega_backgrounds_start -= (uint32_t)surface->row_bytes * surface->height;
            if (ega_backgrounds_start < 0x4000) {
                message_show_about(text_at(background_files[number].name), ":No EGA Memory");
                return 0;
            }
            surface->pixels = visible_screen.pixels + ega_backgrounds_start;
            picture_to_planes(&picture, block);
            picture_planes_copy(&picture, surface);
            large_block_free(picture.pixels);
            large_block_free(block);
        }
        result = background_files[number].loaded = -1;
    }
    return result;
}

/* How a sprite is described in a file. The place of its pixels is counted from two bytes in front of them. */
enum { STORED_SPRITE_SIZE = 14, STORED_SPRITE_START = 10, STORED_PIXELS_START = 2 };

static uint16_t stored_place(const ArchiveItem *headers, int number)
{
    const uint8_t *header = headers->data + number * STORED_SPRITE_SIZE;

    return header[STORED_SPRITE_START] | header[STORED_SPRITE_START + 1] << 8;
}

static Sprite *sprites_describe(const ArchiveItem *headers)
{
    int count = headers->size / STORED_SPRITE_SIZE;
    Sprite *sprites = calloc(count + 1, sizeof(Sprite));

    for (int number = 0; sprites && number < count; number++)
        memcpy(&sprites[number], headers->data + number * STORED_SPRITE_SIZE, STORED_SPRITE_START);
    return sprites;
}

/* 0:1639 - Load sprites that are in two files, one with their headers and one with their pixels;
 * the names of both start with `name`. If `colors` is given, all sprites get these colors in place
 * of their own ones. NULL if something goes wrong. */
Sprite *sprites_load(char *name, Archive *archive, uint8_t colors[16])
{
    Sprite *sprites = 0;
    ArchiveItem headers, pixels;
    char file_name[13];

    strcpy(file_name, name);
    strcat(file_name, "HDR.LZW");
    if (archive_load(file_name, archive, &headers)) {
        sprites = sprites_describe(&headers);
        sprite_count = sprites_count(&headers, sprites);
        if (sprite_count) {
            strcpy(file_name, name);
            strcat(file_name, "DAT.LZW");
            if (archive_seek(file_name, archive, &pixels))
                if (load_pixels(&pixels, archive, &headers, sprites, colors) == 0) {
                    message_show_about(file_name, no_dos_memory_text);
                    heap_free(sprites);
                    sprites = 0;
                }
            if (graphics_display == 4)
                heap_free(plane_sizes);
        } else {
            message_show_about(name, ":Header Scan failed");
            heap_free(sprites);
            sprites = 0;
        }
        archive_item_free(&headers);
    }
    return sprites;
}

/* 0:16f9 - Count the sprites, and for EGA cards, find out how much memory they need. The count is 0
 * if there is not enough memory for the list of sizes, or if the sprites are too large for one
 * block. Original quirk: in the second case, nobody frees the list. */
int16_t sprites_count(ArchiveItem *headers, Sprite *sprites)
{
    uint16_t largest = 0, end = 2, number, size;
    int16_t count;

    count = headers->size / STORED_SPRITE_SIZE;
    if (graphics_display == 4) {
        plane_sizes = heap_reserve(count * 2);
        if (plane_sizes == 0)
            count = 0;
        else {
            for (number = 0; number < (uint16_t)count; number++) {
                size = sprites[number].height * ((uint16_t)(sprites[number].width + 7) >> 3) * 5;
                plane_sizes[number] = size;
                end += size;
                if (largest < size)
                    largest = size;
            }
            if ((int32_t)end + largest > 0xff00)
                count = 0;
            else
                plane_block_size = end + largest;
        }
    }
    return count;
}

/* 0:17b2 - Load the pixels of some sprites. If their file is missing, the player is told and they
 * stay without pixels. False if there is not enough memory. */
int16_t load_pixels(ArchiveItem *pixels, Archive *archive, ArchiveItem *headers, Sprite *sprites, uint8_t colors[16])
{
    int16_t number;
    uint16_t units;
    uint8_t *block, *place;
    uint32_t size;

    archive_read_size(archive, &size);
    pixels->size = size;
    if (graphics_display == 4)
        units = (uint16_t)(plane_block_size + 17) >> 4;
    else
        units = (uint16_t)(pixels->size + 17) >> 4;
    pixels->data = block = large_block_reserve(units);
    if (block == 0)
        return 0;
    lzss_unpack(archive->file, block + STORED_PIXELS_START, pixels->entry->size - 4);
    for (number = 0; number < sprite_count; number++)
        sprites[number].pixels = block + stored_place(headers, number);
    if (colors)
        for (number = 0; number < sprite_count; number++)
            sprite_remap_colors(colors, &sprites[number]);
    if (graphics_display == 4)
        for (number = sprite_count - 1; number >= 0; number--) {
            place = sprites[number].pixels;
            sprites[number].pixels = block + (plane_block_size -= plane_sizes[number]);
            picture_to_planes(&sprites[number], place);
        }
    return -1;
}

/* 0:199e - NULL is allowed. */
void sprites_free(Sprite *sprites)
{
    if (sprites) {
        picture_free(sprites);
        heap_free(sprites);
    }
}
