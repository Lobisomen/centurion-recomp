/* Not in the original: a box that explains the line of a menu, or the button of a battle, that the player points at. It appears after
 * half a second and never changes anything else. Whoever waits for the player calls help_open before that and help_close afterwards;
 * in between, click_wait calls help_follow. */
#include "game.h"

#include <stdio.h>

/* DELAY is in ticks of the timer, 72.8 a second; UNDER_TEXT is how many rows of a line are empty below its letters */
enum { NOTHING = 0x100, DELAY = 36, LINE_GAP = 1, BORDER = 7, UNDER_TEXT = 3 };

/* Where the box goes, so that it covers neither the menu nor the numbers next to it */
typedef enum { OVER_CITY, IN_PANEL, BESIDE_MENU, UNDER_MENU, UNDER_BUTTONS } Place;

static const char *const tribute_help[] = {
    "Unrest falls by 10 per turn.",
    "Unrest falls by 5 per turn.",
    "Unrest rises by 5 per turn.",
    "Unrest rises by 10 per turn.",
    "Unrest rises by 20 per turn."
};
static const char *const legion_help[] = {
    "4200 infantry.",
    "4200 infantry, 300 cavalry.\nYou must be a Tribune.",
    "6000 infantry, 600 cavalry.\nYou must be a Consul."
};
static const char *const ship_help[] = {
    "Speed: fast. Durability: weak.\nHolds 50 foot soldiers.\nCosts 5 talents.",
    "Speed: good. Durability: good.\nHolds 100 foot soldiers.\nCosts 10 talents.",
    "Speed: slow. Durability: strong.\nHolds 200 foot soldiers.\nCosts 20 talents."
};
static const char *const flagship_help[] = {
    "Fast and turns quickly, but can't take\nmuch damage. Holds 50 foot soldiers.",
    "Good speed, and sturdier than a\nTrireme. Holds 100 foot soldiers.",
    "Slow, but takes the most damage and\nrams hardest. Holds 200 foot soldiers."
};
static const char *const formation_help[] = {
    "Two lines of infantry. Cavalry\non both flanks and in the\nsecond line.",
    "The infantry forms a wedge that\npoints at the enemy. Cavalry\non both flanks.",
    "The second line stands to the\nright. Cavalry on the left flank\nand behind the right.",
    "The second line stands to the\nleft. Cavalry on the right flank\nand behind the left."
};

static const char FRONTAL_ASSAULT[] = "The whole army marches\nstraight at the enemy.";
static const char STAND_FAST[] = "Your cohorts stay in formation\nand let the enemy come.";
static const char MASS_TROOPS[] = "The reserves close up with the\nfront line. Then all of them\nwait for the enemy.";
static const char *const tactic_help[4][5] = {          /* for each formation, as in battle_plans */
    { FRONTAL_ASSAULT,
      "The second line moves aside.\nThis opens lanes for enemy\nelephants to pass through.",
      "The center breaks through and\nturns to both sides. The flanks\nadvance less far.",
      "Both flanks move around the\nenemy. The center advances\na little.",
      STAND_FAST },
    { FRONTAL_ASSAULT,
      "The point of the wedge falls\nback to draw the enemy in. The\ncavalry rides around them.",
      "The whole army moves forward.\nPart of the reserves closes in\nbehind the point first.",
      "The wedge spreads out into a\nstraight line and waits for\nthe enemy.",
      STAND_FAST },
    { FRONTAL_ASSAULT,
      "The front line advances, the\nright side furthest. The reserves\nswing out to the right.",
      "The left cavalry rides around the\nenemy. The reserves cross over\nto the left and follow.",
      MASS_TROOPS, STAND_FAST },
    { FRONTAL_ASSAULT,
      "The right cavalry rides around the\nenemy. The reserves cross over\nto the right and follow.",
      "The front line advances, the\nleft side furthest. The reserves\nmove up behind it.",
      MASS_TROOPS, STAND_FAST }
};
static const char *const button_help[] = {              /* as battle_buttons */
    "Shows the orders of all your units.\nTo give new orders, click a unit.",
    "Continues the battle.",
    "All your units attack the nearest enemy.\nFor a single unit, click it first.",
    "All your units leave the battlefield.\nFor a single unit, click it first."
};

static bool open, shown;
static Menu *menu;                      /* NULL = the buttons of a battle */
static uint16_t pointed_at = NOTHING;
static uint32_t since;
static uint8_t taxed;                   /* the province that the player sets the tribute of, ALL_PROVINCES for all of them */

void help_set_province(uint8_t province)
{
    taxed = province;
}

/* What would come in every turn with a level of tribute, as in turn_end */
static const char *describe_tribute(uint16_t level)
{
    static char text[80];
    uint16_t talents = 0, province;

    for (province = 0; province < 27; province++)
        if (provinces[province].status && (taxed == province || taxed == ALL_PROVINCES))
            talents += provinces[province].income * provinces[province].status / 4 * level / 4;
    if (level == 0)
        snprintf(text, sizeof text, "No tribute.\n%s", tribute_help[level]);
    else
        snprintf(text, sizeof text, "%d talent%s per turn.\n%s", talents, talents == 1 ? "" : "s", tribute_help[level]);
    return text;
}

static const char *find(uint16_t item, const char **title, Place *place)
{
    const char *const *texts = NULL;
    uint16_t count = 0;

    if (item == NOTHING)
        return NULL;
    if (!menu) {
        *title = battle_button_names[item];
        *place = UNDER_BUTTONS;
        return button_help[item];
    }
    *title = menu->items[item].text;
    if (menu == &tribute_menu || menu == &tribute_policy_menu) {
        *place = OVER_CITY;
        return item < 5 ? describe_tribute(item) : NULL;
    }
    if (menu == &legion_type_menu)
        texts = legion_help, count = 3, *place = IN_PANEL;
    else if (menu == &formation_menu)
        texts = formation_help, count = 4, *place = BESIDE_MENU;
    else if (menu == &battle_plan_menu)
        texts = tactic_help[roman_formation], count = 5, *place = BESIDE_MENU;
    else if (menu == &ship_type_menu) {
        texts = ship_help, count = 3, *place = OVER_CITY;
        if (item < count)
            *title = ship_type_names[item];
    } else if (menu == &flagship_menu) {                /* only has the types that the fleet has */
        for (count = 0; count < 3; count++)
            if (menu->items[item].text == ship_type_names[count]) {
                *place = UNDER_MENU;
                return flagship_help[count];
            }
        return NULL;
    }
    return item < count ? texts[item] : NULL;
}

/* Up to `end`, or as much as there is room for */
static void draw_part(const char *text, const char *end, int16_t x, int16_t y)
{
    char part[64];
    size_t length = strcspn(text, end);

    length = length < sizeof part ? length : sizeof part - 1;
    memcpy(part, text, length);
    part[length] = 0;
    text_draw(part, x, y);
}

static void show(const char *title, const char *text, Place place)
{
    uint16_t old_draw = draw_color, old_text = text_color;
    int16_t line_height = font.height + font.line_spacing + LINE_GAP;
    int16_t width = text_width((char *)title), lines = 1, left, top, y;
    const char *line;

    for (line = text; line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL) {
        int16_t wide = text_width((char *)line);

        width = wide > width ? wide : width;
        lines++;
    }
    width += 2 * BORDER;
    lines = lines * line_height - UNDER_TEXT + 2 * BORDER - 1; /* from now on in pixels */
    switch (place) {
    case OVER_CITY:
        left = 160 - width / 2;
        top = 32 - lines / 2;
        break;
    case IN_PANEL:
        left = menu->area.left + 75 - width / 2;
        top = menu->area.bottom - lines - 5;
        break;
    case BESIDE_MENU:
        left = 317 - width;
        top = 2;
        break;
    case UNDER_MENU:
        left = (menu->area.left + menu->area.right - width) / 2;
        top = menu->area.bottom + 4;
        break;
    default:
        left = 317 - width;
        top = 23;
        break;
    }
    cursor_push(0);
    display_keep();
    draw_box(left, top, left + width, top + lines, menu_color);
    y = top + BORDER;
    text_color = COLOR_WHITE;
    draw_part(title, ":", left + BORDER, y);             /* the price comes behind it in a menu */
    text_color = COLOR_BLACK;
    for (line = text; line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL)
        draw_part(line, "\n", left + BORDER, y += line_height);
    draw_color = old_draw;
    text_color = old_text;
    cursor_pop();
    shown = true;
}

/* Has to come before anything else is drawn. */
void help_hide(void)
{
    if (shown) {
        cursor_push(0);
        display_restore();
        cursor_pop();
        shown = false;
    }
    since = timer_ticks;
}

void help_open(Menu *for_menu)
{
    open = true;
    menu = for_menu;
    pointed_at = NOTHING;
}

void help_close(void)
{
    help_hide();
    open = false;
}

/* The player has got to a line, NO_MENU_ITEM for none. */
void help_follow_item(uint16_t item)
{
    const char *title, *text;
    Place place;

    if (item != pointed_at || !help_is_on()) {
        help_hide();
        pointed_at = item;
    } else if (!shown && timer_ticks - since >= player_ticks(DELAY)) {
        text = find(item, &title, &place);
        if (text)
            show(title, text, place);
    }
}

void help_follow(void)
{
    uint16_t button;

    if (!open)
        return;
    if (menu) {
        help_follow_item(menu_item_at(menu, &mouse_position));
        return;
    }
    for (button = 0; button < 4; button++)
        if (rect_contains(mouse_position.x, mouse_position.y, &battle_buttons[button]))
            break;
    help_follow_item(button < 4 ? button : NOTHING);
}
