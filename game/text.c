#include "game.h"

/* 0:36eb - Let the player change a line of text. Its memory must be filled up with zeros. The white
 * block behind the text counts for max_width, the width in pixels. Returns false if the player
 * gives up with Escape. */
int16_t text_edit(char *text, Point *place, int16_t max_length, int16_t max_width)
{
    uint16_t end, old_end;
    int16_t length, block, bottom;
    uint16_t old_color;
    uint8_t key;

    bottom = font.height + place->y + 1;
    block = font.widths['M' - ' '];
    old_color = draw_color;
    text_draw(text, place->x, place->y);
    end = text_width(text) + place->x;
    draw_color = COLOR_WHITE;
    draw_filled(end, place->y, block + end, bottom);
    length = text_length(text);
    keyboard_for_text(true);
    for (;;) {
        key = key_wait();
        switch (key) {
        default:
            draw_color = old_color;
            draw_filled(end, place->y, block + end, bottom);
            if (length < max_length && (uint16_t)(max_width - block + place->x - 1) > end) {
                text[length] = key;
                length++;
            }
            text_draw(text, place->x, place->y);
            end = text_width(text) + place->x;
            draw_color = COLOR_WHITE;
            draw_filled(end, place->y, block + end, bottom);
            break;
        case 8:
            old_end = text_width(text) + place->x;
            if (--length < 0)
                length = 0;
            text[length] = 0;
            end = text_width(text) + place->x;
            draw_color = old_color;
            draw_filled(end, place->y, block + old_end, bottom);
            draw_color = COLOR_WHITE;
            draw_filled(end, place->y, block + end, bottom);
            break;
        case 13:
            keyboard_for_text(false);
            return -1;
        case 27:
            keyboard_for_text(false);
            return 0;
        }
    }
}

/* 0:6525 - Some messages come in several versions with a '~' between them. Returns a random one of
 * the first three; the text is cut apart in the process. With fewer than three versions the last
 * one comes up more often. */
char *text_pick_variant(char *text)
{
    uint16_t wanted, number;
    char *start = text, *end;

    wanted = (uint8_t)(random_below(3) + 1);
    for (number = 0; number < wanted; number++) {
        start = text;
        end = strchr(text, '~');
        if (end) {
            *end = 0;
            text = end + 1;
        }
    }
    return start;
}

/* 0:675c - The result is overwritten by the next call. */
char *roman_numeral(uint16_t number)
{
    uint8_t hundreds, tens;

    tens = hundreds = 0;
    if (number > 999)
        strcpy(roman_text, roman_too_large);
    else {
        while (number >= 100) {
            hundreds++;
            number -= 100;
        }
        while (number >= 10) {
            tens++;
            number -= 10;
        }
        strcpy(roman_text, roman_hundreds[hundreds]);
        strcat(roman_text, roman_tens[tens]);
        strcat(roman_text, roman_ones[number]);
    }
    return roman_text;
}

/* 0:89c8 - Draw one or more lines of text, starting at (x, y). */
void text_draw(char *text, int16_t x, int16_t y)
{
    char letter;
    uint8_t line_height;
    int16_t letter_x, line_y, width, top;
    uint16_t old_color;
    char *line;

    line_height = font.height + font.line_spacing;
    letter_x = x;
    line_y = y;
    if (text_color & 0x8000 && *text) {
        old_color = draw_color;
        draw_color = (text_color & 0xf0) >> 4;
        line = text;
        do {
            if (*line == '\n')
                line++;
            width = text_width(line);
            top = font.tops[0] + line_y - 1;
            draw_filled(letter_x - 1, top - 1, width + letter_x, (line_y += line_height) - 1);
            line = strchr(line, '\n');
        } while (line);
        line_y = y;
        draw_color = old_color;
    }
    while ((letter = *text++) != 0) {
        if (letter == '\n') {
            letter_x = x;
            line_y += line_height;
        } else if (letter >= ' ') {
            text_draw_letter(letter, letter_x, line_y);
            letter_x += font.widths[letter - ' '] + font.letter_spacing;
        }
    }
}

/* 0:8aca */
void text_draw_number(int32_t number, int16_t x, int16_t y)
{
    char text[34];

    text_draw(long_to_text(number, text), x, y);
}

/* 0:8af4 - Draw a number that ends at x. */
void text_draw_number_right(int32_t number, int16_t right, int16_t y)
{
    char text[34];

    text_draw_right(long_to_text(number, text), right, y);
}

/* 0:8b1e */
void text_draw_number_on_field(int32_t value, int16_t x, int16_t y, int16_t width)
{
    int16_t top = y + *font.tops;

    draw_filled(x, top, x + width, top + font.height);
    text_draw_number(value, x, y);
}

/* 0:8b58 - The number and the field end at x. */
void text_draw_number_right_on_field(int32_t value, int16_t x, int16_t y, int16_t width)
{
    int16_t top = y + *font.tops;

    draw_filled(x - width, top, x, top + font.height);
    text_draw_number_right(value, x, y);
}

/* 0:8b92 - The game never uses this one and the next one. */
void text_draw_on_field(char *text, int16_t x, int16_t y, int16_t width)
{
    int16_t top = y + *font.tops;

    draw_filled(x, top, x + width, top + font.height);
    text_draw(text, x, y);
}

/* 0:8bc9 - The same with the middle of the text at x. The field is half a text too wide on the
 * right. */
void text_draw_centered_on_field(char *text, int16_t x, int16_t y)
{
    uint16_t top;
    int16_t width;

    top = y + *font.tops;
    width = text_width(text);
    draw_filled(x - width / 2, top, x + width, top + font.height);
    text_draw_centered(text, x, y);
}

/* 0:8c10 - Draw lines of text with their middle at x. The original cuts the text apart for a moment.
 * Here every line is copied instead, because Windows does not let a program change its constants. */
void text_draw_centered(char *text, int16_t x, int16_t y)
{
    while (text) {
        char *end = strchr(text, '\n');
        size_t length = end ? (size_t)(end - text) : strlen(text);
        char line[length + 1];

        memcpy(line, text, length);
        line[length] = 0;
        text_draw(line, x - (uint16_t)text_width(line) / 2, y);
        y += font.height + font.line_spacing;
        text = end ? end + 1 : NULL;
    }
}

/* 0:8c66 - Draw a line of text that ends at x. */
void text_draw_right(char *text, int16_t right, int16_t y)
{
    text_draw(text, right - text_width(text), y);
}

/* 0:8c84 - Width of the first line in pixels. Control characters and characters above 127 count as
 * nothing. */
int16_t text_width(char *text)
{
    int16_t width = 0;

    if (text && *text)
        while (*text && *text != '\n') {
            if (*text >= ' ')
                width += font.widths[*text - ' '] + font.letter_spacing;
            text++;
        }
    return width;
}

/* 0:8ccb - Rectangle around a text of one or more lines, with its middle at (x, y). It is never
 * narrower than min_width. Returns `box`. */
Rect text_box(char *text, int16_t min_width, int16_t extra_lines, int16_t x, int16_t y)
{
    int16_t line_height, lines, width, line_width;
    char *line;
    Rect box;

    line_height = font.height + font.line_spacing;
    lines = extra_lines;
    width = min_width;
    if (text_length(text)) {
        line = text;
        do {
            if (*line == '\n')
                line++;
            line_width = text_width(line);
            width = line_width < width ? width : line_width;
            lines++;
            line = strchr(line, '\n');
        } while (line);
    }
    box.left = x - width / 2;
    box.right = width / 2 + x;
    box.top = y - lines * line_height / 2;
    box.bottom = lines * line_height / 2 + y;
    return box;
}
