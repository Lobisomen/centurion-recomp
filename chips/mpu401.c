/* The MPU-401: the card between the PC and a Roland. It gets commands, and after some of them the bytes of a MIDI
 * message. The messages wait here until midi_tick sends them through the cable. */
#include "chips.h"

#include <string.h>

enum { RESET = 0xFF, ANSWER = 0xFE, NOTHING_TO_READ = 0x80 };
enum { INSTRUMENT = 0xC0, SYSTEM_MESSAGE = 0xF0, SYSTEM_MESSAGE_END = 0xF7 };   /* MIDI: the first byte, and the last */

typedef struct {
    uint8_t bytes[LONGEST_MIDI_MESSAGE];
    int size;
    int ticks;                          /* if it is not a message: that nothing is sent for so long */
} Message;

static bool has_answer;
static Message message;                 /* the one that the PC is writing */
static Message waiting[1024];
static int waiting_count;
static int pause;                       /* ticks that are left of a wait */

/* The card is always ready for the next byte. */
uint8_t mpu401_state(void)
{
    return has_answer ? 0 : NOTHING_TO_READ;
}

uint8_t mpu401_read(void)
{
    has_answer = false;
    return ANSWER;
}

/* A message can leave out its first byte, if that is the same as in the last one. */
static void begin_message(void)
{
    message.size = message.size && message.bytes[0] < SYSTEM_MESSAGE;
}

void mpu401_command(uint8_t command)
{
    has_answer = true;
    begin_message();
    if (command == RESET)
        message.size = waiting_count = 0;
}

/* Only a damaged song has more events in one tick than there is room for. */
static void add(Message next)
{
    if (waiting_count < (int)(sizeof waiting / sizeof *waiting))
        waiting[waiting_count++] = next;
}

static bool is_complete(void)
{
    const uint8_t first = message.bytes[0], last = message.bytes[message.size - 1];

    if (first >= SYSTEM_MESSAGE)
        return first == SYSTEM_MESSAGE && last == SYSTEM_MESSAGE_END;
    return message.size == ((first & 0xE0) == INSTRUMENT ? 2 : 3);      /* INSTRUMENT, and the pressure on all keys */
}

void mpu401_write(uint8_t byte)
{
    const bool is_end = byte == SYSTEM_MESSAGE_END && message.size && message.bytes[0] == SYSTEM_MESSAGE;

    if (byte & 0x80 && !is_end)
        message.size = 0;
    else if (message.size == 0)
        return;                         /* it belongs to nothing */
    if (message.size < (int)sizeof message.bytes)
        message.bytes[message.size++] = byte;
    if (is_complete()) {
        add(message);
        begin_message();
    }
}

void midi_wait(int ticks)
{
    add((Message){ .ticks = ticks });
}

/* Whatever is at the end of the cable, if it is no Roland, has the instruments of General MIDI. Those of the songs that
 * come nearest: */
static uint8_t general_instrument(uint8_t rolands)
{
    static const uint8_t numbers[][2] = {
        { 36, 97 },                             /* Soundtrack */
        { 48, 48 }, { 49, 48 },                 /* String Section 1 and 2 */
        { 52, 40 }, { 54, 42 }, { 56, 43 },     /* Violin, Cello, Contrabass */
        { 57, 46 }, { 58, 46 }, { 59, 24 },     /* Harp 1 and 2, Guitar */
        { 73, 73 }, { 75, 72 },                 /* Flute, Piccolo */
        { 82, 71 }, { 84, 68 },                 /* Clarinet, Oboe */
        { 88, 56 }, { 90, 57 }, { 92, 60 },     /* Trumpet, Trombone, French Horn */
        { 94, 58 }, { 95, 61 },                 /* Tuba, Brass Section */
        { 103, 13 }, { 104, 12 },               /* Xylophone, Marimba */
        { 112, 47 }, { 121, 112 },              /* Timpani, Triangle: a little bell */
        { 122, 55 }                             /* Orchestra Hit */
    };

    for (size_t i = 0; i < sizeof numbers / sizeof *numbers; i++)
        if (numbers[i][0] == rolands)
            return numbers[i][1];
    return rolands;
}

/* System messages are for a Roland only, and nothing else has to wait for them. */
static void send_waiting(void (*send)(const uint8_t *bytes, int size), bool roland)
{
    int sent = 0;

    while (sent < waiting_count && !pause) {
        Message *next = &waiting[sent++];
        const bool is_wait = next->size == 0;

        if (!roland && (is_wait || next->bytes[0] == SYSTEM_MESSAGE))
            continue;
        if (is_wait) {
            pause = next->ticks;
            continue;
        }
        if (!roland && (next->bytes[0] & 0xF0) == INSTRUMENT)
            next->bytes[1] = general_instrument(next->bytes[1]);
        send(next->bytes, next->size);
    }
    waiting_count -= sent;
    memmove(waiting, waiting + sent, (size_t)waiting_count * sizeof *waiting);
}

/* The song goes on when everything else has been sent. */
void midi_tick(void (*send)(const uint8_t *bytes, int size), bool roland, void (*tick)(void))
{
    if (pause)
        pause--;
    if (!pause)
        send_waiting(send, roland);
    if (!pause) {
        tick();
        send_waiting(send, roland);
    }
}
