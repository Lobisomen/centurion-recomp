/* Small letters for the window that asks for the game. Those of the game are not there yet at that time. */
#include "pc.h"

/* The rows of each letter from the top to the bottom, with | between; the last two are below the line. The first one is
 * the space, and all others follow as in ASCII. */
static const char *const letters[] = {
    "  ", "#|#|#|#|#| |#", "# #|# #", " # # | # # |#####| # # |#####| # # | # # ", "  #  | ####|# #  | ### |  # #|#### |  #  ",
    "##  #|##  #|   # |  #  | #   |#  ##|#  ##", " ##  |#  # |#  # | ##  |# # #|#  # | ## #", "#|#", " #|# |# |# |# |# | #",
    "# | #| #| #| #| #|# ", "     | # # |  #  |#####|  #  | # # ", "     |     |  #  |  #  |#####|  #  |  #  ",
    "  |  |  |  |  | #| #|# ", "   |   |   |   |###", " | | | | | |#", "    #|    #|   # |  #  | #   |#    |#    ",
    " ### |#   #|#   #|#   #|#   #|#   #| ### ", " # |## | # | # | # | # |###", " ### |#   #|    #|   # |  #  | #   |#####",
    " ### |#   #|    #|  ## |    #|#   #| ### ", "   # |  ## | # # |#  # |#####|   # |   # ",
    "#####|#    |#### |    #|    #|#   #| ### ", " ### |#    |#    |#### |#   #|#   #| ### ",
    "#####|    #|   # |  #  |  #  | #   | #   ", " ### |#   #|#   #| ### |#   #|#   #| ### ",
    " ### |#   #|#   #| ####|    #|    #| ### ", " | | |#| | |#", "  |  |  | #|  | #| #|# ", "   #|  # | #  |#   | #  |  # |   #",
    "    |    |    |####|    |####", "#   | #  |  # |   #|  # | #  |#   ", " ### |#   #|    #|  ## |  #  |     |  #  ",
    " ### |#   #|# ###|# # #|# ## |#    | ####", " ### |#   #|#   #|#####|#   #|#   #|#   #",
    "#### |#   #|#   #|#### |#   #|#   #|#### ", " ####|#    |#    |#    |#    |#    | ####",
    "#### |#   #|#   #|#   #|#   #|#   #|#### ", "#####|#    |#    |#### |#    |#    |#####",
    "#####|#    |#    |#### |#    |#    |#    ", " ####|#    |#    |#  ##|#   #|#   #| ####",
    "#   #|#   #|#   #|#####|#   #|#   #|#   #", "###| # | # | # | # | # |###", "    #|    #|    #|    #|    #|#   #| ### ",
    "#   #|#  # |# #  |##   |# #  |#  # |#   #", "#    |#    |#    |#    |#    |#    |#####",
    "#     #|##   ##|# # # #|#  #  #|#     #|#     #|#     #", "#   #|##  #|##  #|# # #|#  ##|#  ##|#   #",
    " ### |#   #|#   #|#   #|#   #|#   #| ### ", "#### |#   #|#   #|#### |#    |#    |#    ",
    " ### |#   #|#   #|#   #|# # #|#  # | ## #", "#### |#   #|#   #|#### |# #  |#  # |#   #",
    " ####|#    |#    | ### |    #|    #|#### ", "#####|  #  |  #  |  #  |  #  |  #  |  #  ",
    "#   #|#   #|#   #|#   #|#   #|#   #| ### ", "#   #|#   #|#   #|#   #|#   #| # # |  #  ",
    "#     #|#     #|#     #|#  #  #|#  #  #|#  #  #| ## ## ", "#   #|#   #| # # |  #  | # # |#   #|#   #",
    "#   #|#   #| # # |  #  |  #  |  #  |  #  ", "#####|    #|   # |  #  | #   |#    |#####", "##|# |# |# |# |# |##",
    "#    |#    | #   |  #  |   # |    #|    #", "##| #| #| #| #| #|##", "  #  | # # |#   #",
    "     |     |     |     |     |     |     |#####", "# | #", "     |     | ### |    #| ####|#   #| ####",
    "#    |#    |#### |#   #|#   #|#   #|#### ", "    |    | ###|#   |#   |#   | ###",
    "    #|    #| ####|#   #|#   #|#   #| ####", "     |     | ### |#   #|#####|#    | ### ", "  ##| #  |####| #  | #  | #  | #  ",
    "     |     | ####|#   #|#   #|#   #| ####|    #| ### ", "#    |#    |#### |#   #|#   #|#   #|#   #", "#| |#|#|#|#|#",
    "  #|   |  #|  #|  #|  #|  #|  #|## ", "#   |#   |#  #|# # |##  |# # |#  #", "#|#|#|#|#|#|#",
    "       |       |###### |#  #  #|#  #  #|#  #  #|#  #  #", "     |     |#### |#   #|#   #|#   #|#   #",
    "     |     | ### |#   #|#   #|#   #| ### ", "     |     |#### |#   #|#   #|#   #|#### |#    |#    ",
    "     |     | ####|#   #|#   #|#   #| ####|    #|    #", "    |    |# ##|##  |#   |#   |#   ",
    "     |     | ####|#    | ### |    #|#### ", " #  | #  |####| #  | #  | #  |  ##", "     |     |#   #|#   #|#   #|#   #| ####",
    "     |     |#   #|#   #| # # | # # |  #  ", "       |       |#  #  #|#  #  #|#  #  #|#  #  #| ## ## ",
    "     |     |#   #| # # |  #  | # # |#   #", "     |     |#   #|#   #|#   #|#   #| ####|    #| ### ",
    "     |     |#####|   # |  #  | #   |#####", "  #| # | # |#  | # | # |  #", "#|#|#|#|#|#|#|#|#", "#  | # | # |  #| # | # |#  ",
    "     |     |     | ## #|# ## "
};

/* What the names of folders may have besides: three signs each, the letter, the one of the above that it is made of, and
 * its mark. Any other letter is a box. */
static const char marked[] =
    "áa'àa`âa^äa:ãa~åaoçc,ée'èe`êe^ëe:íi'ìi`îi^ïi:ñn~óo'òo`ôo^öo:õo~úu'ùu`ûu^üu:ýy'ÿy:¡! ¿? "
    "ÁA'ÀA`ÂA^ÄA:ÃA~ÅAoÇC,ÉE'ÈE`ÊE^ËE:ÍI'ÌI`ÎI^ÏI:ÑN~ÓO'ÒO`ÔO^ÖO:ÕO~ÚU'ÙU`ÛU^ÜU:ÝY'";
static const char unknown[] = "#####|#   #|#   #|#   #|#   #|#   #|#####";

static const char *mark_rows(uint32_t mark)
{
    return mark == '\'' ? " #|# " : mark == '`' ? "# | #" : mark == '^' ? " # |# #" : mark == '~' ? " # #|# # "
         : mark == 'o' ? "##|##" : mark == ':' ? "   |# #" : mark == ',' ? " #|# " : "";
}

static int width_of(const char *rows)
{
    const char *end = SDL_strchr(rows, '|');

    return (int)(end ? (size_t)(end - rows) : SDL_strlen(rows));
}

/* `from` = the first row that is drawn */
static void draw_rows(SDL_Renderer *renderer, const char *rows, float x, float y, int from)
{
    float left = x;

    for (int row = 0; *rows; rows++)
        if (*rows == '|') {
            row++;
            x = left;
        } else {
            if (*rows == '#' && row >= from)
                SDL_RenderFillRect(renderer, &(SDL_FRect){ x, y + (float)row, 1, 1 });
            x++;
        }
}

/* The next letter of a text; returns how wide it is, with the space behind it. It is only measured without a renderer. */
int font_letter(SDL_Renderer *renderer, const char **text, float x, float y)
{
    enum { ABOVE_SMALL = -1, ABOVE_LARGE = -3, BELOW = 7 };
    uint32_t letter = SDL_StepUTF8(text, NULL), mark = 0;
    const char *rows = letter >= ' ' && letter <= '~' ? letters[letter - ' '] : NULL;

    for (const char *next = marked; !rows && *next;) {
        uint32_t whole = SDL_StepUTF8(&next, NULL), base = SDL_StepUTF8(&next, NULL);

        mark = SDL_StepUTF8(&next, NULL);
        if (whole == letter) {
            rows = letters[base - ' '];
            letter = base;
        }
    }
    if (!rows) {
        rows = unknown;
        mark = 0;
    }
    if (renderer) {
        bool small = letter >= 'a' && letter <= 'z';
        const char *above = mark_rows(mark);

        draw_rows(renderer, rows, x, y, letter == 'i' && mark ? 2 : 0);         /* without its point */
        if (*above)
            draw_rows(renderer, above, x + (float)((width_of(rows) - width_of(above)) / 2),
                      y + (mark == ',' ? BELOW : small ? ABOVE_SMALL : ABOVE_LARGE), 0);
    }
    return width_of(rows) + 1;
}

int font_width(const char *text)
{
    int width = -1;

    while (*text)
        width += font_letter(NULL, &text, 0, 0);
    return width;
}

void font_draw(SDL_Renderer *renderer, const char *text, float x, float y)
{
    while (*text)
        x += (float)font_letter(renderer, &text, x, y);
}
