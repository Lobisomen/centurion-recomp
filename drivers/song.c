/* Reading a song. In the original, this is in the functions `play` and `tick` of every driver. */
#include "drivers.h"

void song_begin(Song *song, const uint8_t *bytes)
{
    song->bytes = bytes;
    song->start = song->position = (uint16_t)(bytes[0] | bytes[1] << 8);
    song->ticks_to_wait = 0;
    song->playing = true;
}

/* Play all events of this tick. The original never comes back from a damaged song in which no event waits; here it just
 * ends. */
bool song_tick(Song *song, void (*play_event)(const uint8_t *values))
{
    enum { END = 0xFC, AGAIN = 0x80, FAR_TOO_MANY = 0x4000 };
    uint8_t byte;

    if (song->ticks_to_wait) {
        song->ticks_to_wait--;
        return true;
    }
    for (int events = 0; events < FAR_TOO_MANY; events++) {
        byte = song->bytes[song->position];
        if (byte == END) {
            if (song->bytes[song->position + 1] != AGAIN)
                break;
            song->position = song->start;
            continue;
        }
        song->left_out = !(byte & 0x80);
        if (!song->left_out) {
            song->position++;
            song->channel = byte & 0xF;
            song->kind = byte & 0xF0;
        }
        if (!song->left_out || !song->ignored) {
            song->value_count = song->kind == INSTRUMENT ? 1 : 2;
            play_event(song->bytes + song->position);
        }
        song->position += song->value_count;
        byte = song->bytes[song->position++];
        if (byte) {
            song->ticks_to_wait = byte - 1;
            return true;
        }
    }
    song->playing = false;
    return false;
}
