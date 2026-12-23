#include "../game/game.h"

enum { WINDOW_SIZE = 4096, WINDOW_START = 0xFEE, SHORTEST = 3, PACKED_END = -1 };

static uint8_t unpacked_window[WINDOW_SIZE];
static int16_t packed_file;
static uint16_t packed_place, packed_in_buffer, packed_left;

/* 0:02a2 - Read the next part of the file into file_buffer, and return its first byte. */
static int packed_read(void)
{
    uint16_t size = min(packed_left, 1024), done;

    packed_left -= size;
    if (size == 0 || dos_read(packed_file, file_buffer, size, &done) || done == 0)
        return PACKED_END;
    packed_in_buffer = done;
    packed_place = 0;
    return (uint8_t)file_buffer[0];
}

/* 0:028a - The next byte, or PACKED_END */
static int packed_next(void)
{
    packed_place++;
    return packed_place < packed_in_buffer ? (uint8_t)file_buffer[packed_place] : packed_read();
}

/* 0:01dc - Every group of 8 things starts with a byte that has a bit for each of them, the lowest one first: 1 = plain
 * byte, 0 = reference. A reference has 12 bits for the place in the window and 4 for the length. */
void lzss_unpack(int16_t file, uint8_t *to, uint16_t packed_size)
{
    int place = WINDOW_START, bits = 0, byte, from, length;

    packed_file = file;
    packed_left = packed_size;
    packed_in_buffer = 0;
    if (packed_read() != PACKED_END)
        packed_place = 0xFFFF;          /* packed_next returns the first byte again */
    memset(unpacked_window, ' ', WINDOW_SIZE);  /* the original leaves out the last 18 bytes; no file refers to them */
    for (;;) {
        bits >>= 1;
        if (!(bits & 0x100)) {
            if ((byte = packed_next()) == PACKED_END)
                return;
            bits = byte | 0xFF00;
        }
        if ((byte = packed_next()) == PACKED_END)
            return;
        if (bits & 1) {
            *to++ = unpacked_window[place] = (uint8_t)byte;
            place = (place + 1) % WINDOW_SIZE;
            continue;
        }
        from = byte;
        if ((byte = packed_next()) == PACKED_END)
            return;
        from |= (byte & 0xF0) << 4;
        for (length = (byte & 15) + SHORTEST; length > 0; length--) {
            *to++ = unpacked_window[place] = unpacked_window[from++ % WINDOW_SIZE];
            place = (place + 1) % WINDOW_SIZE;
        }
    }
}
