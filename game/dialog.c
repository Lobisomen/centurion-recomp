#include "game.h"

/* 0:59f8 - Show a message until the player clicks or presses a key. */
void message_show(char *text)
{
    Rect window;

    if (text) {
        cursor_push(0);
        window = text_box(text, text_width(continue_text), 1, 159, 99);
        screen_save_area(window.left -= 7, window.top -= 7, window.right += 7, window.bottom += 7);
        draw_box(window.left, window.top, window.right, window.bottom, menu_color);
        text_color = COLOR_BLACK;
        text_draw_centered(text, (window.right + window.left) / 2, window.top + 7);
        text_color = COLOR_WHITE;
        text_draw_centered(continue_text, 159, window.bottom - 15);
        confirm_wait();
        screen_show_area(window.left, window.top, window.right, window.bottom);
        cursor_pop();
    }
}

/* 0:5abe - Show a message that starts with a name, for example of a file. */
void message_show_about(char *text, char *about)
{
    strcpy(file_buffer, text);
    strcat(file_buffer, about);
    message_show(file_buffer);
}

/* 0:5c44 - Ask a question; true for yes. "No" is selected at first. */
int16_t question_ask(char *text)
{
    uint16_t answer;
    int16_t middle, height;

    cursor_push(0);
    yes_no_menu.area = text_box(text, 74, 1, 159, 99);
    middle = ((yes_no_menu.area.right += 7) - (yes_no_menu.area.left -= 7)) / 2;
    yes_no_items[0].area.left = middle - 30;
    yes_no_items[0].area.right = middle - 2;
    yes_no_items[1].area.left = middle + 6;
    yes_no_items[1].area.right = middle + 30;
    height = (yes_no_menu.area.bottom += 7) - (yes_no_menu.area.top -= 7);
    yes_no_items[0].area.top = yes_no_items[1].area.top = height - 16;
    yes_no_items[0].area.bottom = yes_no_items[1].area.bottom = height - 6;
    screen_save_area(yes_no_menu.area.left, yes_no_menu.area.top, yes_no_menu.area.right, yes_no_menu.area.bottom);
    menu_draw(&yes_no_menu, 2);
    text_color = COLOR_WHITE;
    text_draw_centered(text, (yes_no_menu.area.right + yes_no_menu.area.left) / 2, yes_no_menu.area.top + 7);
    answer = menu_choose(&yes_no_menu, 1);
    screen_show_area(yes_no_menu.area.left, yes_no_menu.area.top, yes_no_menu.area.right, yes_no_menu.area.bottom);
    cursor_pop();
    return answer == 0;
}
