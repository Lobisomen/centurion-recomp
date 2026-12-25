/* Not in the original: a sea that moves, for the battles of ships. It works like the water of the title: the picture never changes,
 * but five of its colors go round. There, thin strokes follow the currents, and the light runs along them. Here is a sea of our own,
 * made the same way when the first battle needs it. Only a VGA can change its colors, so the sea of the other cards stays plain. */
#include "game.h"

#include <math.h>

enum { WIDE = 320, HIGH = 186, SHADES = 5 };
enum { FIRST_COLOR = 251, STEP = 15 };          /* no picture of the game has these colors; a step takes that many ticks */
enum { SHORTEST = 16, LONGEST = 44 };           /* strokes, in pixels to each side of where they begin */

static const uint8_t shades[SHADES][3] = { { 26, 27, 63 }, { 23, 24, 63 }, { 21, 21, 63 }, { 19, 20, 60 }, { 17, 18, 56 } };

typedef float Field[HIGH][WIDE];
typedef struct {
    int16_t x, y;
    float time;                                 /* that the light needs to come here, in steps; negative before the beginning */
} Place;

static uint8_t sea[HIGH][WIDE];                 /* 0 to 4, or NONE while it is being made */
static bool made, moving;
static uint32_t chance;

/* ---- Making the sea. It has random numbers of its own, so that those of the game stay as they are. */

static float any(void)
{
    chance = chance * 1664525 + 1013904223;
    return (float)(chance >> 8) / 0x1000000;
}

static int below(int limit)
{
    return (int)(any() * (float)limit);
}

/* Smooth hills from 0 to 1, with a new height every so many pixels */
static void hills(Field field, int across, int down)
{
    enum { MOST = 12 };
    float heights[MOST + 2][MOST];
    int columns = WIDE / across;

    for (int row = 0; row < HIGH / down + 2; row++)
        for (int column = 0; column < columns; column++)
            heights[row][column] = any();
    for (int y = 0; y < HIGH; y++)
        for (int x = 0; x < WIDE; x++) {
            const float *upper = heights[y / down], *lower = heights[y / down + 1];
            int left = x / across % columns, right = (left + 1) % columns;
            float to_right = (float)(x % across) / (float)across, to_lower = (float)(y % down) / (float)down;

            to_right *= to_right * (3 - 2 * to_right);
            to_lower *= to_lower * (3 - 2 * to_lower);
            field[y][x] = (upper[left] * (1 - to_right) + upper[right] * to_right) * (1 - to_lower)
                + (lower[left] * (1 - to_right) + lower[right] * to_right) * to_lower;
        }
}

/* A wave between -1 and 1, that takes so many pixels across and down until it begins again */
static float wave(int x, int y, float across, float down)
{
    return sinf(6.2832f * ((float)x / across + (float)y / down));
}

/* All the water flows to the right, in long bends that places above each other share. Some bands of it are faster. */
static void make_currents(Field right, Field down)
{
    for (int y = 0; y < HIGH; y++)
        for (int x = 0; x < WIDE; x++) {
            float speed = 1.2f + 0.35f * wave(x, y, 700, 95) + 0.15f * wave(x, y, -260, 60);
            float slope = 0.05f + 0.24f * wave(x, y, 250, 420) + 0.1f * wave(x, y, 140, -330);

            right[y][x] = speed;
            down[y][x] = speed * slope;
        }
}

static uint8_t shade_at(float start, float time)
{
    float shade = fmodf(start + time, SHADES);

    return (uint8_t)((int)(shade < 0 ? shade + SHADES : shade) % SHADES);
}

/* How many places of a stroke would look like the strokes beside it */
static int alike(const Place *stroke, int length, float start)
{
    static const int8_t beside[4][2] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };
    int count = 0;

    for (int i = 0; i < length; i++)
        for (int side = 0; side < 4; side++) {
            int x = stroke[i].x + beside[side][0], y = stroke[i].y + beside[side][1];

            count += x >= 0 && x < WIDE && y >= 0 && y < HIGH && sea[y][x] == shade_at(start, stroke[i].time);
        }
    return count;
}

/* Strokes begin at random places and follow the current both ways, until they are long enough or meet another one. The light is
 * faster where the current is. */
static void make_sea(void)
{
    enum { NOTHING, HEAD, TAIL };
    static Field right, down, phases;           /* the last one: where in the round of the shades the strokes of a place are */
    static float starts[HIGH][WIDE];
    static uint8_t ends[HIGH][WIDE];
    static uint16_t order[HIGH * WIDE];

    chance = 1;
    make_currents(right, down);
    hills(phases, 32, 15);
    memset(sea, NONE, sizeof sea);
    memset(ends, NOTHING, sizeof ends);
    for (int i = 0; i < HIGH * WIDE; i++) {
        int other = below(i + 1);

        order[i] = order[other];
        order[other] = (uint16_t)i;
    }
    for (int i = 0; i < HIGH * WIDE; i++) {
        Place stroke[2 * LONGEST + 1] = { { (int16_t)(order[i] % WIDE), (int16_t)(order[i] / WIDE), 0 } };
        int length = 1, most = SHORTEST + below(LONGEST - SHORTEST + 1), last[2] = { 0, 0 };
        bool joined = false;
        float start = 0;

        if (sea[stroke->y][stroke->x] != NONE)
            continue;
        sea[stroke->y][stroke->x] = SHADES;     /* so that it does not meet itself */
        for (int way = 0; way < 2; way++) {
            float x = (float)stroke->x + 0.5f, y = (float)stroke->y + 0.5f, time = 0, half = way ? -0.5f : 0.5f;

            for (int here = 0; here < most;) {
                Place next, *before = &stroke[last[way]];
                float speed_right = right[before->y][before->x], speed_down = down[before->y][before->x];
                float speed = max(hypotf(speed_right, speed_down), 0.001f);

                x += speed_right / speed * half;
                y += speed_down / speed * half;
                time += half / min(max(speed * 3.4f, 2.5f), 6.0f);
                next = (Place){ (int16_t)floorf(x), (int16_t)floorf(y), time };
                if (next.x == before->x && next.y == before->y)
                    continue;
                if (next.x < 0 || next.x >= WIDE || next.y < 0 || next.y >= HIGH)
                    break;
                if (sea[next.y][next.x] != NONE) {      /* the light goes on from one stroke to the next, but not to those beside it */
                    if (!joined && ends[next.y][next.x] == (way ? HEAD : TAIL)) {
                        start = starts[next.y][next.x] - time;
                        joined = true;
                    }
                    break;
                }
                sea[next.y][next.x] = SHADES;
                stroke[last[way] = length++] = next;
                here++;
            }
        }
        if (!joined) {
            float first = phases[stroke->y][stroke->x] * 10 + any(), least = 1e9f;

            for (int more = 0; more < SHADES; more++) {
                float unlike = (float)alike(stroke, length, first + (float)more) + any() / 2;

                if (unlike < least) {
                    least = unlike;
                    start = first + (float)more;
                }
            }
        }
        for (int j = 0; j < length; j++) {
            sea[stroke[j].y][stroke[j].x] = shade_at(start, stroke[j].time);
            starts[stroke[j].y][stroke[j].x] = start + stroke[j].time;
        }
        ends[stroke[last[1]].y][stroke[last[1]].x] = TAIL;
        ends[stroke[last[0]].y][stroke[last[0]].x] = HEAD;
    }
    made = true;
}

/* ---- For the battle */

/* Draw a part of the sea. If it does not move, this is draw_filled. */
void sea_draw(int16_t left, int16_t top, int16_t right, int16_t bottom)
{
    int first, last;

    if (graphics_display != 2 || !animations_are_smooth()) {
        draw_filled(left, top, right, bottom);
        return;
    }
    if (!made)
        make_sea();
    if (!moving) {
        for (uint16_t i = 0; i < SHADES; i++)
            color_set(FIRST_COLOR + i, shades[i][0], shades[i][1], shades[i][2]);
        vga_colors_turn(FIRST_COLOR, SHADES, STEP);
        moving = true;
    }
    first = max(left, draw_target.clip.left);
    last = min(right, draw_target.clip.right);
    for (int y = max(top, draw_target.clip.top); y <= min(min(bottom, draw_target.clip.bottom), HIGH - 1); y++)
        for (int x = first; x <= last; x++)
            draw_target.pixels[draw_target.row_offsets[y] + x] = (uint8_t)(FIRST_COLOR + sea[y][x]);
}

/* After the battle */
void sea_end(void)
{
    if (moving)
        vga_colors_turn(FIRST_COLOR, SHADES, 0);
    moving = false;
}
