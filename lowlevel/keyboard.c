#include "../game/game.h"

/* 0:03aa - Character of the next key that was pressed, or 0 if there is none. Special keys and Ctrl+S are skipped.
 * Insert (52h) and Alt with the left arrow (9Bh) count as character 10h, which stands for a click. */
uint8_t key_poll(void)
{
    uint8_t letter, key;

    do {
        if (!bios_key(&letter, &key))
            return 0;
        if (key == 0x52 || key == 0x9B)
            letter = 0x10;
        if (letter == 0x13)
            letter = 0;
    } while (letter == 0);
    return letter;
}

/* 0:04ed - Forget the keys that were pressed but not read yet. */
void keys_clear(void)
{
    uint8_t unused[2];

    while (bios_key(&unused[0], &unused[1]))
        ;
}

/* 0:03ff - Runs whenever a key is pressed or let go. `code` is what came from the keyboard: the number of the key, and
 * 80h more when it is let go. `shift` is the byte of the BIOS for Shift, Ctrl and so on. Ctrl+S turns the sound on and
 * off. The BIOS gets every key as well; that part is not here. */
void keyboard_interrupt(uint8_t code, uint8_t shift)
{
    uint8_t key = code & 0x7F, held;

    shift_keys = shift;
    if (code == 0x1F && shift & 4) {
        sound_on ^= 0xFF;
        return;
    }
    if (display_kind != 6) {
        if (key == 0x4E || key == 0x4A)
            return;
    } else if (key == 0x29)             /* two of the arrows have other numbers on a Tandy */
        key = 0x48;
    else if (key == 0x2B)
        key = 0x4B;
    if (key < 0x47 || key > 0x51)
        return;
    arrow_last = arrow_bits[key - 0x47];
    held = arrows_held | arrow_last;
    if (code & 0x80) {
        arrow_repeats = 0xFE;
        held ^= arrow_last;
    }
    arrow_repeats++;
    arrows_held = held;
}
