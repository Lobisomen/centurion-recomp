/* Not in the original: gliding ships, the same idea as in glide.c. The game draws a sea battle 24 times a second, but a ship moves only
 * every 9 to 22 ticks, by up to 4 pixels, and a shot by 6 or 15. So its picture has only the sea meanwhile, and the window draws the
 * rest on its way. A ship arrives when its next step is due; oars, fire and ramp stay with it. A shot cannot turn, so it flies ahead to
 * where its next step will take it: it must not be behind when it hits. The game knows nothing of this. */
#include "game.h"

enum { PICTURE = 3 };                           /* ticks from one picture of the game to the next */

typedef struct {
    const Sprite *sprite;
    int16_t x, y;                               /* for the game */
    int16_t ship;                               /* the one it belongs to, or -1 */
    Point place;                                /* of this ship */
    float step_x, step_y, most;                 /* of a shot, and how much of its next step it may fly */
    uint32_t began;
    uint8_t ticks;
} Part;

typedef struct {
    float from_x, from_y;
    Point to;
    uint32_t began, ticks;
} Trip;

typedef struct {
    Part parts[GLIDE_MOST];
    int count;
} Scene;

static Scene shown, next;
static Trip trips[2];
static bool recording, gliding;

/* From 0 to 1 */
static float part_over(const Trip *trip)
{
    float passed = (float)(timer_ticks - trip->began) + tick_part();

    return passed >= (float)trip->ticks ? 1 : passed / (float)trip->ticks;
}

static void find_ship(const Trip *trip, float *x, float *y)
{
    float part = part_over(trip);

    *x = trip->from_x + ((float)trip->to.x - trip->from_x) * part;
    *y = trip->from_y + ((float)trip->to.y - trip->from_y) * part;
}

static void put_ship(uint16_t ship)
{
    trips[ship] = (Trip){ ship_positions[ship].x, ship_positions[ship].y, ship_positions[ship], timer_ticks, 0 };
}

/* The ship has moved, and will not do so again for so many ticks. */
void ship_glide(uint16_t ship, uint16_t ticks)
{
    Trip *trip = &trips[ship];
    float x, y;

    find_ship(trip, &x, &y);
    *trip = (Trip){ x, y, ship_positions[ship], timer_ticks, ticks };
}

/* Before the ships are at their first places */
void ships_glide_begin(void)
{
    glide_begin_battle();
    put_ship(0);
    put_ship(1);
    recording = gliding = false;
}

/* The game begins with a new picture. What sea_battle_draw gets from now on is for the window. */
void ships_glide_record(void)
{
    recording = animations_are_smooth();
    next.count = 0;
    for (uint16_t ship = 0; ship < 2; ship++) {
        Trip *trip = &trips[ship];

        if (!gliding || part_over(trip) >= 1) {
            if (trip->to.x != ship_positions[ship].x || trip->to.y != ship_positions[ship].y || !gliding)
                put_ship(ship);
        } else
            trip->to = ship_positions[ship];    /* the edge of the sea can push a ship back */
    }
}

/* Right after screen_flip */
void ships_glide_show(void)
{
    if (recording)
        shown = next;
    gliding = recording;
    recording = false;
}

/* The ships and all else come back into the picture of the game. */
void ships_glide_end(void)
{
    if (gliding) {
        uint8_t color = draw_color;

        draw_color = 9;
        sea_draw(0, 0, 319, 185);
        draw_color = color;
        for (int i = 0; i < shown.count; i++)
            sprite_draw(shown.parts[i].sprite, shown.parts[i].x, shown.parts[i].y);
        screen_flip();
        gliding = false;
    }
}

static Part *add_part(const Sprite *sprite, int16_t x, int16_t y)
{
    if (!recording || next.count == GLIDE_MOST) {
        sprite_draw(sprite, x, y);
        return NULL;
    }
    next.parts[next.count] = (Part){ .sprite = sprite, .x = x, .y = y, .ship = -1 };
    return &next.parts[next.count++];
}

/* ---- Instead of sprite_draw: something that stays where it is, a part of a ship, and a shot */

void sea_battle_draw(const Sprite *sprite, int16_t x, int16_t y)
{
    add_part(sprite, x, y);
}

void sea_battle_draw_on_ship(const Sprite *sprite, int16_t x, int16_t y, uint16_t ship)
{
    Part *part = add_part(sprite, x, y);

    if (part) {
        part->ship = (int16_t)ship;
        part->place = ship_positions[ship];
    }
}

/* It flies `step` pixels every so many ticks, and has `left` pixels to go. */
void sea_battle_draw_shot(const Sprite *sprite, uint16_t missile, int16_t step, int16_t left, uint8_t ticks)
{
    Part *part = add_part(sprite, missile_positions[missile].x, missile_positions[missile].y);

    if (part && left > 0) {
        part->step_x = (float)(heading_dx(missile_heading[missile]) * step) / 256;
        part->step_y = (float)(heading_dy(missile_heading[missile]) * step) / 256;
        part->most = min((float)left / (float)step, (float)(ticks + PICTURE) / (float)ticks);
        part->began = timer_started_at[missile % 2 * 8 + 1];
        part->ticks = ticks;
    }
}

/* ---- For the window; see glide.c */

bool ships_glide(void)
{
    return gliding;
}

int ships_glide_pictures(GlidePicture pictures[GLIDE_MOST])
{
    float x[2], y[2];

    find_ship(&trips[0], &x[0], &y[0]);
    find_ship(&trips[1], &x[1], &y[1]);
    for (int i = 0; i < shown.count; i++) {
        const Part *part = &shown.parts[i];

        pictures[i] = (GlidePicture){ part->sprite, part->x, part->y };
        if (part->ship >= 0) {
            pictures[i].x += x[part->ship] - (float)part->place.x;
            pictures[i].y += y[part->ship] - (float)part->place.y;
        } else if (part->ticks) {
            float steps = ((float)(timer_ticks - part->began) + tick_part()) / part->ticks;

            steps = min(steps, part->most);
            pictures[i].x += part->step_x * steps;
            pictures[i].y += part->step_y * steps;
        }
    }
    return shown.count;
}
