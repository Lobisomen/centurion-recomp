#include "library.h"

int16_t text_length(const char *text)
{
    return (int16_t)strlen(text);
}

int16_t to_upper(int16_t letter)
{
    return letter >= 'a' && letter <= 'z' ? letter - 'a' + 'A' : letter;
}

int16_t absolute(int16_t number)
{
    return number < 0 ? -number : number;
}

char *int_to_text(int16_t number, char *to)
{
    return long_to_text(number, to);
}

char *long_to_text(int32_t number, char *to)
{
    char digits[10];
    uint32_t rest = number < 0 ? 0 - (uint32_t)number : (uint32_t)number;
    int count = 0;
    char *place = to;

    do
        digits[count++] = (char)('0' + rest % 10);
    while (rest /= 10);
    if (number < 0)
        *place++ = '-';
    while (count)
        *place++ = digits[--count];
    *place = 0;
    return to;
}

void text_to_upper(char *text)
{
    for (; *text; text++)
        *text = (char)to_upper(*text);
}

void text_erase(char *text)
{
    while (*text)
        *text++ = 0;
}

static int to_lower(char letter)
{
    return letter >= 'A' && letter <= 'Z' ? letter - 'A' + 'a' : letter;
}

/* With small letters, as in the original: that decides where a line between two words is sorted. */
int16_t text_compare(const char *a, const char *b)
{
    while (*a && to_lower(*a) == to_lower(*b)) {
        a++;
        b++;
    }
    return to_lower(*a) - to_lower(*b);
}
