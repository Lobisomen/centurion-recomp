/* SDL turns names of files and texts for windows into the form that Windows has for letters, and back. For that it wants
 * three functions of a library, libiconv. This is all of it that SDL needs: UTF-8, UTF-16 and UTF-32. */
#include <SDL3/SDL.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void *libiconv_open(const char *to, const char *from);
size_t libiconv(void *how, char **from, size_t *left, char **to, size_t *room);
int libiconv_close(void *how);

typedef struct {
    int from, to;                       /* 8, 16 or 32 bits */
} Conversion;

static int bits_of(const char *form)    /* 0 = unknown */
{
    static const struct {
        const char *name;
        int bits;
    } forms[] = { { "UTF-8", 8 }, { "UTF-16LE", 16 }, { "WCHAR_T", 16 }, { "UCS-2-INTERNAL", 16 }, { "UTF-32LE", 32 } };

    for (size_t i = 0; i < SDL_arraysize(forms); i++)
        if (SDL_strcasecmp(form, forms[i].name) == 0)
            return forms[i].bits;
    return 0;
}

void *libiconv_open(const char *to, const char *from)
{
    Conversion *how = malloc(sizeof *how);

    if (how) {
        *how = (Conversion){ bits_of(from), bits_of(to) };
        if (how->from && how->to)
            return how;
        free(how);
    }
    errno = EINVAL;
    return (void *)-1;
}

int libiconv_close(void *how)
{
    free(how);
    return 0;
}

/* ---- One letter. These return how many bytes it has, or, as a negative number, what is wrong: EINVAL if its end is
 * missing, EILSEQ if it is none. */

static bool is_letter(uint32_t letter)
{
    return letter < 0xD800 || (letter > 0xDFFF && letter <= 0x10FFFF);
}

static int read_utf8(const uint8_t *from, size_t left, uint32_t *letter)
{
    static const uint32_t first_with[] = { 0, 0, 0x80, 0x800, 0x10000 };
    int size = *from < 0x80 ? 1 : *from < 0xC2 ? 0 : *from < 0xE0 ? 2 : *from < 0xF0 ? 3 : *from < 0xF5 ? 4 : 0;

    if (size == 0)
        return -EILSEQ;
    if (left < (size_t)size)
        return -EINVAL;
    *letter = size == 1 ? *from : *from & 0x7Fu >> size;
    for (int i = 1; i < size; i++) {
        if ((from[i] & 0xC0) != 0x80)
            return -EILSEQ;
        *letter = *letter << 6 | (from[i] & 0x3F);
    }
    return *letter >= first_with[size] && is_letter(*letter) ? size : -EILSEQ;
}

static int read_utf16(const uint8_t *from, size_t left, uint32_t *letter)
{
    uint16_t halves[2];

    if (left < 2)
        return -EINVAL;
    memcpy(halves, from, 2);
    *letter = halves[0];
    if (is_letter(*letter))
        return 2;
    if (halves[0] > 0xDBFF)
        return -EILSEQ;
    if (left < 4)
        return -EINVAL;
    memcpy(halves, from, 4);
    *letter = 0x10000 + ((halves[0] - 0xD800u) << 10) + (halves[1] - 0xDC00u);
    return halves[1] >= 0xDC00 && halves[1] <= 0xDFFF ? 4 : -EILSEQ;
}

static int read_letter(int bits, const uint8_t *from, size_t left, uint32_t *letter)
{
    if (bits == 8)
        return read_utf8(from, left, letter);
    if (bits == 16)
        return read_utf16(from, left, letter);
    if (left < 4)
        return -EINVAL;
    memcpy(letter, from, 4);
    return is_letter(*letter) ? 4 : -EILSEQ;
}

static int write_letter(int bits, uint32_t letter, uint8_t to[4])
{
    int size = letter < 0x80 ? 1 : letter < 0x800 ? 2 : letter < 0x10000 ? 3 : 4;

    if (bits == 32) {
        memcpy(to, &letter, 4);
        return 4;
    }
    if (bits == 16) {
        uint16_t halves[2] = { (uint16_t)letter };

        if (letter >= 0x10000) {
            halves[0] = (uint16_t)(0xD800 + ((letter - 0x10000) >> 10));
            halves[1] = (uint16_t)(0xDC00 + (letter & 0x3FF));
        }
        memcpy(to, halves, 4);
        return letter < 0x10000 ? 2 : 4;
    }
    for (int i = size - 1; i > 0; i--, letter >>= 6)
        to[i] = (uint8_t)(0x80 | (letter & 0x3F));
    to[0] = (uint8_t)(size == 1 ? letter : 0xF00u >> size | letter);
    return size;
}

/* ---- A text */

size_t libiconv(void *how, char **from, size_t *left, char **to, size_t *room)
{
    const Conversion *conversion = how;

    while (from && *from && *left) {
        uint32_t letter = 0;
        uint8_t bytes[4];
        int taken = read_letter(conversion->from, (const uint8_t *)*from, *left, &letter);
        int made = taken < 0 ? 0 : write_letter(conversion->to, letter, bytes);

        if (taken < 0 || (size_t)made > *room) {
            errno = taken < 0 ? -taken : E2BIG;
            return (size_t)-1;
        }
        memcpy(*to, bytes, (size_t)made);
        *from += taken;
        *left -= (size_t)taken;
        *to += made;
        *room -= (size_t)made;
    }
    return 0;
}
