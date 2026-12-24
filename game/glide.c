/* Not in the original: units that glide over the battlefield. The game moves them six times a second, and all at the same moment. In
 * between, the window draws them on their way, as finely as it can, and each unit changes its picture at a moment of its own. The game
 * knows nothing of this: its own picture has only the empty battlefield meanwhile, and gets the units back when they stand still. */
#include "game.h"
#include <math.h>

enum { ROUND = 12, MOMENTS = 8, MOST_UNITS = 36 };      /* a round in ticks */

typedef struct {
    bool known;                                 /* whether the unit was there in the round before */
    BattleCell cell;
    float step_x, step_y;                       /* how far it goes in a round */
    float line_x, line_y;                       /* from the squares to the line on which it marches; see even_out */
    float off_x, off_y;                         /* how far it still is from that line; see come_into_line */
    GlidePicture last;
    uint16_t last_picture;
    bool moved, turned;                         /* in the round before */
} Way;

typedef struct {
    GlidePicture before, now;
    GlidePicture before_between, now_between;   /* what comes after half a round, if anything, and its place from that of the picture before */
    float step_x, step_y;
    int moment;
} Glider;

static Way ways[MOST_UNITS + 1];
static uint16_t listed[MOST_UNITS];             /* the unit of each entry in battle_draw_list */
static Glider gliders[MOST_UNITS];              /* in the order in which they are drawn */
static int glider_count;
static uint32_t round_began;
static uint16_t battles;
static bool gliding, prepared;

void glide_begin_battle(void)
{
    memset(ways, 0, sizeof ways);
    gliding = prepared = false;
    battles++;
}

/* The units stand in line before the first round. From there, each one goes on at its own moment. */
void glide_from_line(void)
{
    if (!animations_are_smooth() || battle_unit_count > MOST_UNITS + 1)
        return;
    battle_draw_clear();
    for (uint16_t unit = 1; unit < battle_unit_count; unit++)
        if (battle_units[unit].condition != 4) {
            uint16_t entry = battle_draw_count;

            battle_draw_add(unit, 0);
            ways[unit].known = true;
            ways[unit].cell = battle_units[unit].cell;
            ways[unit].last = battle_draw_picture(entry);
            ways[unit].last_picture = battle_draw_list[entry].picture;
        }
}

/* The last entry in battle_draw_list is this unit. */
void glide_note_unit(uint16_t unit)
{
    if (battle_draw_count && battle_draw_count <= MOST_UNITS)
        listed[battle_draw_count - 1] = unit;
}

/* While a unit marches from one square to the next, its pictures lead it there step by step. */
static void find_step(Way *way, const BattleUnit *unit, const BattleDraw *entry)
{
    Point from, to;

    if (entry->step == 0) {
        way->step_x = way->step_y = 0;
        if (way->known && (unit->action & 15) == 1) {
            BattleCell cell = unit->cell;

            battle_cell_to_screen(&way->cell, &from);
            battle_cell_to_screen(&cell, &to);
            way->step_x = (float)(to.x - from.x) / battle_animation_steps[entry->animation];
            way->step_y = (float)(to.y - from.y) / battle_animation_steps[entry->animation];
        }
    }
    way->cell = unit->cell;
}

/* Where the men stand in the pictures of the marching infantry (their heads), against the first picture of the same direction. The
 * barbarians have pictures of their own; everyone else has those of the legionaries. */
static const struct {
    int8_t x, y;
} standing[2][4][6] = {
    {
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { 0, 0 }, { -1, 0 }, { -2, 0 }, { -2, 0 }, { -1, 0 }, { -1, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { -1, 0 }, { -1, 0 }, { 0, 0 } },
        { { 0, 0 }, { -1, 0 }, { -1, 0 }, { -1, 0 }, { 0, 0 }, { -1, 0 } },
    },
    {
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, -1 }, { 1, -1 }, { 1, 0 } },
        { { 0, 0 }, { -1, 0 }, { -2, 0 }, { -2, -1 }, { -1, -1 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { -1, 0 }, { -1, 0 }, { -1, -1 } },
        { { 0, 0 }, { -1, 0 }, { -1, 0 }, { -1, 0 }, { 0, 0 }, { -1, 0 } },
    },
};

/* The same for the horses: of the cavalry, of the commander, and of a commander of the barbarians. Their riders bounce up and down on them. */
static const Point horses[3][4][5] = {
    {
        { { 0, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 0, 0 } },
        { { 0, 0 }, { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 } },
        { { 0, 0 }, { 0, 0 }, { -1, 1 }, { -2, 0 }, { 0, 0 } },
        { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 0 } },
    },
    {
        { { 0, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 0, 0 } },
        { { 0, 0 }, { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 } },
        { { 0, 0 }, { 0, 0 }, { -1, 1 }, { -1, 0 }, { 0, 0 } },
        { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 0 } },
    },
    {
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 } },
        { { 0, 0 }, { 0, 0 }, { -1, 0 }, { -1, 0 }, { 0, 0 } },
        { { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 1, 0 } },
    },
};

/* And for the bodies of the elephants */
static const Point elephants[4][8] = {
    { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, -1 }, { 1, 0 }, { 1, -1 }, { 1, 0 }, { 1, 0 } },
    { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, -1 }, { 0, 0 }, { 0, -1 }, { 0, 0 }, { 0, 0 } },
    { { 0, 0 }, { -1, 0 }, { -1, 0 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { 1, 0 }, { -1, 0 } },
    { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 0 }, { 0, 0 } },
};

/* Theirs are other pictures. */
bool enemies_are_barbarians(void)
{
    return (enemy_army.nation >= 11 && enemy_army.nation <= 14) || (enemy_army.nation >= 23 && enemy_army.nation <= 26);
}

/* Where the head is in a marching picture of the legionaries */
int marching_head(int direction, int pose)
{
    return standing[0][direction][pose].x;
}

/* Infantry marches with the animations 4 to 7, cavalry with 20 to 23, a commander with 44 to 47 and an elephant with 68 to 71,
 * one for each direction. */
enum { INFANTRY = 4, CAVALRY = 20, COMMANDER = 44, STANDING_ELEPHANT = 64, ELEPHANT = 68, DIRECTIONS = 4, ENEMY = 191 };

static bool marches(const BattleDraw *entry)
{
    int first = entry->animation - entry->animation % DIRECTIONS;

    return first == INFANTRY || first == CAVALRY || first == COMMANDER || first == ELEPHANT;
}

/* Where the men or horses stand in this step of an animation, with the original's place for it */
static Point stands_at(const BattleDraw *entry, int step)
{
    FrameOffset offset = battle_frame_offsets[entry->animation][step];
    Point place = { offset.x, offset.y };
    bool barbarians = entry->picture >= ENEMY && enemies_are_barbarians();
    int direction = entry->animation % DIRECTIONS;

    if (entry->animation >= ELEPHANT) {
        place.x += elephants[direction][step].x;
        place.y += elephants[direction][step].y;
    } else if (entry->animation >= CAVALRY) {
        const Point *horse = &horses[entry->animation < COMMANDER ? 0 : barbarians ? 2 : 1][direction][step];

        place.x += horse->x;
        place.y += horse->y;
    } else {
        int pose = battle_frames[entry->animation][step] % 6;

        place.x += standing[barbarians][direction][pose].x;
        place.y += standing[barbarians][direction][pose].y;
    }
    return place;
}

/* The original's places for marching units let them get up to 2 pixels ahead or behind, and jump back. This puts them on the straight
 * line in the middle of those places. */
static void even_out(GlidePicture *picture, const Way *way, const BattleDraw *entry)
{
    int steps = battle_animation_steps[entry->animation];
    float x = 0, y = 0;
    Point now;

    if (!marches(entry) || (way->step_x == 0 && way->step_y == 0))
        return;
    now = stands_at(entry, entry->step);
    for (int step = 0; step < steps; step++) {
        Point then = stands_at(entry, step);

        x += (float)(then.x - now.x) - way->step_x * (float)(step - entry->step);
        y += (float)(then.y - now.y) - way->step_y * (float)(step - entry->step);
    }
    picture->x += x / (float)steps;
    picture->y += y / (float)steps;
}

/* Marching, fighting and falling, of the infantry, the cavalry, the commanders and the elephants. A unit that stands shows the same pictures as a
 * marching one, but only one of them. */
static bool moves(const BattleDraw *entry)
{
    return (entry->animation >= 4 && entry->animation <= 15) || (entry->animation >= 20 && entry->animation <= 31) || (entry->animation >= 44 && entry->animation <= 55) ||
           (entry->animation >= 68 && entry->animation <= 75);
}

/* The cavalry, the commanders and the elephants turn step by step. */
static bool turns(const BattleDraw *entry)
{
    return (entry->animation >= 32 && entry->animation <= 39) || (entry->animation >= 56 && entry->animation <= 63) || (entry->animation >= 76 && entry->animation <= 83);
}

static uint16_t picture_at(const BattleDraw *entry, int step)
{
    uint8_t frame = battle_frames[entry->animation][0] == 255 ? (uint8_t)step : battle_frames[entry->animation][step];

    return (uint16_t)(frame + battle_first_picture[entry->animation] + (entry->picture >= ENEMY ? ENEMY : 0));
}

/* For two pictures that follow each other when a unit turns, or begins or ends to turn. It may come from any of the marching pictures,
 * but the turn begins with the first one of them. */
static bool turn_step(uint16_t before, uint16_t now, TurnStep *step)
{
    static const struct {
        uint16_t first, poses;
    } kinds[3] = { { 45, 5 }, { 117, 5 }, { 191, 8 } };
    uint16_t side = before >= ENEMY ? ENEMY : 0;
    Point stands = { 0, 0 };

    for (int kind = 0; kind < 3; kind++) {
        int number = before - side - kinds[kind].first, direction = number / kinds[kind].poses, pose = number % kinds[kind].poses;

        if (number >= 0 && direction < DIRECTIONS) {
            stands = kind == 2 ? elephants[direction][pose] : horses[kind == 1 && side && enemies_are_barbarians() ? 2 : kind][direction][pose];
            before -= (uint16_t)pose;
        }
    }
    if (before == now)
        *step = (TurnStep){ NULL, 0, 0, 0, 0 };
    else if (!turn_between(before, now, step))
        return false;
    step->between_x += stands.x;
    step->between_y += stands.y;
    step->x -= stands.x;
    step->y -= stands.y;
    return true;
}

/* An elephant that looks to the upper right stands more than a square ahead of where it is in the original, so it slides far to the side
 * when it turns there or back, and its tower sways in every turn. This puts it on its squares in all four directions, and lets it turn on
 * the spot. */
void elephant_place(GlidePicture *picture, const BattleDraw *entry)
{
    static const Point ahead[DIRECTIONS] = { { 0, 0 }, { 0, 0 }, { 3, 1 }, { -10, 5 } };
    int direction = entry->animation % DIRECTIONS;

    if (!animations_are_smooth() || entry->animation < STANDING_ELEPHANT)
        return;
    if (turns(entry)) {
        int last = battle_animation_steps[entry->animation] - 1;
        const FrameOffset *offsets = battle_frame_offsets[entry->animation];

        for (int step = last; step > entry->step; step--) {
            TurnStep turn;

            if (turn_step(picture_at(entry, step - 1), picture_at(entry, step), &turn)) {
                picture->x += turn.x;
                picture->y += turn.y;
            }
        }
        picture->x += (float)(offsets[last].x - offsets[entry->step].x);
        picture->y += (float)(offsets[last].y - offsets[entry->step].y);
        direction = (picture_at(entry, last) - (entry->picture >= ENEMY ? ENEMY : 0) - 191) / 8;
    }
    picture->x += (float)ahead[direction].x;
    picture->y += (float)ahead[direction].y;
}

/* A unit that begins to march would first have to slide sideways or backwards onto its line. Instead it starts where it stands, and comes into
 * line on its way, with at most half of its speed. */
static void come_into_line(Way *way, Glider *glider)
{
    float off = hypotf(way->off_x, way->off_y);
    float most = hypotf(glider->step_x, glider->step_y) / 2;
    float part = off <= most ? 1 : most / off, x = way->off_x * part, y = way->off_y * part;

    way->off_x -= x;
    way->off_y -= y;
    glider->step_x -= x;
    glider->step_y -= y;
    glider->now.x += way->off_x;
    glider->now.y += way->off_y;
}

/* Instead of battle_draw_units, for a round that has just begun. Returns false if the player does not want it. */
bool glide_round(void)
{
    bool seen[MOST_UNITS + 1] = { false };

    if (!animations_are_smooth() || battle_draw_count > MOST_UNITS || battle_unit_count > MOST_UNITS + 1) {
        memset(ways, 0, sizeof ways);
        gliding = false;
        return false;
    }
    if (!prepared)
        between_prepare();
    prepared = true;
    glider_count = battle_draw_count;
    for (int i = 0; i < glider_count; i++) {
        uint16_t entry = battle_draw_order[i], unit = listed[entry];
        const BattleDraw *drawn = &battle_draw_list[entry];
        Way *way = &ways[unit];
        Glider *glider = &gliders[i];
        TurnStep turn;

        glider->step_x = way->step_x;
        glider->step_y = way->step_y;
        find_step(way, &battle_units[unit], drawn);
        glider->now = battle_draw_picture(entry);
        even_out(&glider->now, way, drawn);
        if (drawn->step == 0) {                 /* it has just arrived where it was going before, or it still stands where it stood */
            GlidePicture place = battle_draw_picture(entry);
            float x = glider->now.x - place.x, y = glider->now.y - place.y;

            way->off_x = way->known ? way->off_x + way->line_x - x : 0;
            way->off_y = way->known ? way->off_y + way->line_y - y : 0;
            way->line_x = x;
            way->line_y = y;
        } else {
            glider->step_x = way->step_x;
            glider->step_y = way->step_y;
        }
        come_into_line(way, glider);
        glider->before = way->known ? way->last : glider->now;
        /* After the last picture of an animation, nobody knows yet how it goes on, so its picture in between waits for the next round. */
        glider->now_between = glider->before_between = (GlidePicture){ NULL, 0, 0 };
        if (moves(drawn) && drawn->step + 1 < battle_animation_steps[drawn->animation])
            glider->now_between.sprite = picture_between(drawn->picture);
        if (way->known && way->moved && (moves(drawn) || turns(drawn)) && drawn->picture == picture_after(way->last_picture))
            glider->before_between.sprite = picture_between(way->last_picture);
        if (turns(drawn) && drawn->step + 1 < battle_animation_steps[drawn->animation] && turn_step(drawn->picture, picture_at(drawn, drawn->step + 1), &turn))
            glider->now_between = (GlidePicture){ turn.between, turn.between_x, turn.between_y };
        if (way->known && (turns(drawn) || way->turned) && turn_step(way->last_picture, drawn->picture, &turn)) {
            glider->step_x = glider->now.x - way->last.x + turn.x;
            glider->step_y = glider->now.y - way->last.y + turn.y;
            if (turn.between)
                glider->before_between = (GlidePicture){ turn.between, turn.between_x, turn.between_y };
        }
        glider->moment = unit * 5 % MOMENTS;    /* neighbours far apart */
        way->last = glider->now;
        way->last_picture = drawn->picture;
        way->moved = moves(drawn);
        way->turned = turns(drawn);
        way->known = seen[unit] = true;
    }
    for (int unit = 0; unit <= MOST_UNITS; unit++)
        ways[unit].known = seen[unit];
    round_began = timer_started_at[0];
    gliding = true;
    return true;
}

/* The units stand still: they come back into the picture of the game, at their places. */
void glide_end(void)
{
    if (gliding) {
        for (int page = 0; page < 2; page++) {  /* EGA and Tandy show two in turn */
            battle_draw_background();
            battle_draw_units();
            screen_flip();
        }
        gliding = false;
    }
}

/* ---- For the window, also for sea battles; see shipglid.c */

bool glide_is_on(void)
{
    return gliding || ships_glide();
}

/* How much of the screen is for the pictures. Below that is the status display of a sea battle. */
int16_t glide_rows(void)
{
    return ships_glide() ? 186 : 200;
}

/* Another number for every battle, because each one loads its pictures again */
uint16_t glide_battle(void)
{
    return battles;
}

/* Where everything is now. Returns how many. */
int glide_pictures(GlidePicture pictures[GLIDE_MOST])
{
    float part = ((float)(timer_ticks - round_began) + tick_part()) / ROUND;

    if (ships_glide())
        return ships_glide_pictures(pictures);
    part = min(part, 1.0f);
    for (int i = 0; i < glider_count; i++) {
        const Glider *glider = &gliders[i];
        float since = part * MOMENTS - (float)glider->moment;   /* the change to the new picture */
        bool changed = since >= 0;
        const GlidePicture *between = changed ? &glider->now_between : &glider->before_between;
        float steps = changed ? part - 1 : part;

        pictures[i] = changed ? glider->now : glider->before;
        if (between->sprite && (changed ? since : since + MOMENTS) >= MOMENTS / 2) {
            pictures[i].sprite = between->sprite;
            pictures[i].x += between->x;
            pictures[i].y += between->y;
        }
        pictures[i].x += glider->step_x * steps;
        pictures[i].y += glider->step_y * steps;
    }
    return glider_count;
}
