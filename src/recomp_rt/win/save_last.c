/* Restore Last Saved Game on the front screen (0.8.0 slice 19, issue 77).
 *
 * The original's Setup Game input 0x81bd70 opens the load list for the item with id 3 (0x81ca55: the file dialog
 * open_file_dialog 0x58f500, callback check_saved_game_file 0x838e10, last argument 5). When the player chooses a
 * file, the dialog input 0x58ff80 closes the dialog (return -9) and leaves two globals (0x590920, 0x590928):
 * 0xdd6be0 = the last argument (5) and 0xdd6be4 = a string of 0x104 bytes from operator new 0x944cf1 (0x58f5bc)
 * that holds the path: the folder of the game options + 0xf, then the name, joined by _makepath 0x945b13
 * (0x59087e). The screen below then gets its input called with -1 and 0xb77c84 = 1, the flag that only the main
 * loop sets for that call. At 0x81c4c0..0x81c4e0 the input reads both globals, writes the file's stem to the last
 * save name (game options + 0x113, _splitpath 0x944cff at 0x81c527), calls load_game_data 0x82a9c0 (0x81c53a)
 * and frees the string (0x944c94). A load that fails does not return to Setup Game (see below).
 *
 * The button does the same without the list: it sets the two globals for the newest saved game of the folder of the
 * list, then calls the original input with -1 and the flag. The button changes no game state itself.
 *
 * A load that fails does not return to Setup Game. The wrap in season.c refuses a save with a damaged season part or
 * one that a newer version made (box "Load Game", return 0), and a refused or failed load with neither error flag
 * 0xdd7134 and 0xdd7138 set ends at 0x81c60f..0x81c67d in the box and exit(-1). So the button takes only a save that
 * the list would show (the archive header test of check_saved_game_file 0x838e10, 0x9331c0 zget_archive_id) and that
 * season.c would not refuse (season_save_refused: the build of the screen asks with a pure read, the click asks again
 * with the news fields, as the load that follows sets that state anyway). A save that fails later, in the original's own load (a damaged
 * file body, another database), meets the same exit as a choice from the list: the button adds no check for it.
 * With no such save the button is grey.
 *
 * The newest save is the first name of the find that the list uses (files.c win_newest_save). The path is
 * the folder string of the game options and the file name as the host lists it. A host name is UTF-8 and so is every
 * path of the runtime (savename.c), so a name with accents loads as it does from the list. */
#include "win.h"
#include "save_last.h"
#include "save_order.h"
#include "season.h"

#include <stdio.h>
#include <string.h>

#define GAME_OPTIONS 0xae3138u      /* pointer to the game options; +0xf is the save folder */
#define FOLDER_BYTES 0x104u         /* the size of the path strings of the file dialog */
#define TEXT_GREY 0xae317eu         /* u16 colour of a greyed item */
#define PENDING_KIND 0xdd6be0u      /* 4 = quick start, 5 = restored game */
#define PENDING_PATH 0xdd6be4u      /* the path string of the choice, freed by the input */
#define PENDING_FLAG 0xb77c84u      /* 1 for the input call that follows a closed screen */
#define OPERATOR_NEW 0x944cf1u      /* cdecl (size) */
#define KIND_RESTORE 5
#define ITEM_TEXT_SIZE 0xc8u
#define LABEL "Restore Last Saved Game"

void o_0081bd70(void);

/* The save folder of the game options (with its trailing backslash), or NULL when it is not set. */
static const char *folder(void)
{
    uint32_t options = rd32(g_mem, GAME_OPTIONS);
    if (options < 0x10000u) return NULL;
    const char *dir = (const char *)(g_mem + options + 0xf);
    return memchr(dir, 0, FOLDER_BYTES) && dir[0] ? dir : NULL;
}

/* The newest save that the list would show and that the load would not refuse (season.c). The load wrap of the
 * original's caller has no way back from a refusal: 0x81c53a returns 0, no error screen is set, and 0x81c60f ends in
 * the box and exit(-1) at 0x81c67d. A save with a damaged season part, or one of a newer version that cannot be
 * read, is therefore skipped, as a file without the archive header is; the next newest save is taken. */
static int accept_build(const char *winpath) { return !season_save_refused(winpath, 0); }   /* pure read */
static int accept_click(const char *winpath) { return !season_save_refused(winpath, 1); }  /* the load follows */

static int newest(char *name, size_t room, int click)
{
    const char *dir = folder();
    return dir && win_newest_save(dir, name, room, click ? accept_click : accept_build);
}

void save_last_item(uint32_t item)
{
    char name[300];
    int has = newest(name, sizeof name, 0);
    wr16(g_mem, item, 0xffff);
    wr16(g_mem, item + 2, has ? 0 : rd16(g_mem, TEXT_GREY));
    win_put_str(item + 4, LABEL, ITEM_TEXT_SIZE);
    wr32(g_mem, item + 0xcc, has ? SAVE_LAST_ID : 0);
    wr32(g_mem, item + 0xd0, 0);
}

int save_last_click(void)
{
    char name[300], path[FOLDER_BYTES];
    const char *dir = folder();
    if (!dir || !newest(name, sizeof name, 1) || !save_join(path, sizeof path, FOLDER_BYTES, dir, name)) {
        fprintf(stderr, "recomp: restore last saved game: no saved game to load\n");
        return 0;
    }
    Cpu saved = cpu;
    uint32_t args[1] = {FOLDER_BYTES};
    uint32_t at = rt_callback(OPERATOR_NEW, 1, args);
    if (rt_unwinding) return 1;
    cpu = saved;
    if (at < 0x10000u) return 0;
    memcpy(g_mem + at, path, strlen(path) + 1);
    fprintf(stderr, "recomp: restore last saved game: %s\n", path);
    uint32_t flag = rd32(g_mem, PENDING_FLAG);
    wr32(g_mem, PENDING_KIND, KIND_RESTORE);
    wr32(g_mem, PENDING_PATH, at);
    wr32(g_mem, PENDING_FLAG, 1);
    wr32(g_mem, cpu.esp + 4, 0xffffffffu);      /* the clicked item: -1, as for the call after the list closes */
    o_0081bd70();
    if (!rt_unwinding) wr32(g_mem, PENDING_FLAG, flag);
    return 1;
}
