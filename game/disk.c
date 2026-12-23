#include "game.h"

/* 0:0ee6 */
void game_quit(int16_t code)
{
    sound_on = 0;
    sound_stop();
    timer_restore();
    text_mode_show();
    program_exit(code);
}

/* 0:1e00 */
void drives_detect(void)
{
    start_drive = drive_current();
    if (start_drive < 2)
        runs_from_floppy = -1;
    if (floppy_drives_count() >= 2)
        two_floppy_drives = -1;
}

/* 0:1e1f - Wait until the disk with the program is there: the original has to load parts of its
 * code again after the pictures from the other disks. */
void program_disk_wait(void)
{
    FoundFile file;
    int16_t found = 0;

    do {
        if (dos_find_first(program_file_name, &file) == 0)
            found = -1;
        else if (runs_from_floppy && two_floppy_drives) {
            drive_select(drive_current() ^ 1);
            if (dos_find_first(program_file_name, &file) == 0)
                found = -1;
        }
        if (found == 0) {
            if (runs_from_floppy)
                message_show("Please Insert Program Disk\nInto Drive A: or B:");
            else {
                message_show("Exiting Program\nCannot Find Overlay File");
                game_quit(4);
            }
        }
    } while (found == 0);
}
