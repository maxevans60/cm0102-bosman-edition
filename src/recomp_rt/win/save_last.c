/* Restore Last Saved Game on the front screen (0.8.0 slice 19, issue 77). */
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

/* The newest save that the list would show and that the load would not refuse (season.c). */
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
