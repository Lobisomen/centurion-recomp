/* The game runs only once at a time: two of them would write to the same saved games. */
#include "pc.h"

#include <windows.h>

static BOOL CALLBACK find_window(HWND window, LPARAM found)
{
    char title[sizeof TITLE + 1], kind[16];

    if (!IsWindowVisible(window) || !GetWindowTextA(window, title, sizeof title) || SDL_strcmp(title, TITLE) != 0
        || !GetClassNameA(window, kind, sizeof kind) || SDL_strcmp(kind, "SDL_app") != 0)
        return TRUE;
    *(HWND *)found = window;
    return FALSE;
}

/* Bring the running game to the front. If it has only just been started, its window may take a moment. */
static void show_the_other(void)
{
    HWND window = NULL;

    for (int tries = 0; tries < 20 && !window; tries++) {
        if (tries)
            Sleep(100);
        EnumWindows(find_window, (LPARAM)&window);
    }
    if (!window)
        return;
    if (IsIconic(window))
        ShowWindowAsync(window, SW_RESTORE);
    SetForegroundWindow(GetLastActivePopup(window));        /* the window itself, or a question that it asks */
}

/* Windows forgets the mark when the program ends, also after a crash. */
bool instance_is_first(void)
{
    HANDLE mark = CreateMutexA(NULL, FALSE, "Local\\Centurion: Defender of Rome");
    DWORD error = GetLastError();

    if (error != ERROR_ALREADY_EXISTS && error != ERROR_ACCESS_DENIED)      /* denied = it runs as administrator */
        return true;
    if (mark)
        CloseHandle(mark);
    show_the_other();
    return false;
}
