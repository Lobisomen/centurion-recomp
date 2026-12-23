/* The game runs only once at a time: two of them would write to the same saved games. */
#include "pc.h"

#include <windows.h>

static BOOL CALLBACK find_window(HWND window, LPARAM found)
{
    char title[100], kind[16];

    if (!IsWindowVisible(window) || !GetWindowTextA(window, title, sizeof title) || SDL_strncmp(title, TITLE, sizeof TITLE - 1) != 0
        || !GetClassNameA(window, kind, sizeof kind) || SDL_strcmp(kind, "SDL_app") != 0)
        return TRUE;
    *(HWND *)found = window;
    return FALSE;
}

static void show(HWND window)
{
    if (IsIconic(window))
        ShowWindowAsync(window, SW_RESTORE);
    SetForegroundWindow(GetLastActivePopup(window));        /* the window itself, or a question that it asks */
}

/* If the game is running, this brings it to the front. While there is no window, the other one has either only just been
 * started or is about to end; in the second case, this one goes on. Windows forgets the mark when the program ends, also
 * after a crash. */
bool instance_is_first(void)
{
    enum { TRIES = 30, PAUSE = 100 };

    for (int i = 0; i < TRIES; i++) {
        HANDLE mark = CreateMutexA(NULL, FALSE, "Local\\Centurion: Defender of Rome");
        DWORD error = GetLastError();
        HWND window = NULL;

        if (error != ERROR_ALREADY_EXISTS && error != ERROR_ACCESS_DENIED)  /* denied = it runs as administrator */
            return true;
        if (mark)
            CloseHandle(mark);
        EnumWindows(find_window, (LPARAM)&window);
        if (window) {
            show(window);
            return false;
        }
        Sleep(PAUSE);
    }
    return false;
}
