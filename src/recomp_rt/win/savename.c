/* Save names (#34, #139, #164). */
#include "win.h"
#include "cp1252.h"
#include "turkish_text.h"

#include <stdio.h>
#include <string.h>

#define GAME_DATE 0xae2c90u        /* s16 day of the year from 0, s16 year */
#define PLAYER_MANAGER 0xb74c26u   /* per player slot, 0x300 bytes apart: the manager */
#define PLAYER_SLOT 0xb77c7au      /* s16: the player slot that has the turn */
#define NAME_BUFFER 0xdd6ed4u      /* the text of the name entry of the file dialog */
#define SAVE_ROUTINE 0x00838e10u   /* the save callback of Save Game */
#define JOB_MANAGER 5              /* staff + 0x28: manager of the national team (0x69ebf5) */
#define JOB_PLAYER_MANAGER 12      /* the other job that 0x69ebf9 accepts */
#define CLUB_MAX 24                /* characters of the club name in the suggestion */
#define NATION_MAX 50              /* characters of the nation's name: the whole field */
#define NAME_BYTES 101             /* the bytes of either name as UTF-8 (cp1252.h), with the end */

static void file_name(char *out, size_t size, const char *in, int max)
{
    if (tr_session()) tr_file_name(out, size, in, max);
    else cp1252_file_name(out, size, in, max);
}

static int leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

/* The game date: day of the year from 0 and year at GAME_DATE, as year, month and day of the month
 * from 1. */
int win_game_date(int *year, int *month, int *day)
{
    int d = (int16_t)rd16(g_mem, GAME_DATE), y = (int16_t)rd16(g_mem, GAME_DATE + 2);
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int m = 0;
    while (m < 11 && d >= days[m] + (m == 1 && leap(y))) d -= days[m] + (m == 1 && leap(y)), m++;
    *year = y, *month = m + 1, *day = d + 1;
    return 1;
}

/* The name of the manager's national team: the nation's name, else the team's long name. Empty when the
 * manager has no national team. */
static void nation_name(char *out, size_t size, uint32_t manager)
{
    int job = (int8_t)g_mem[manager + 0x28];
    uint32_t team = job == JOB_MANAGER || job == JOB_PLAYER_MANAGER ? rd32(g_mem, manager + 0x24) : 0;
    uint32_t nation = team ? rd32(g_mem, team + 0x53) : 0;
    out[0] = 0;
    if (nation) file_name(out, size, (const char *)(g_mem + nation + 4), NATION_MAX);
    if (team && !out[0]) file_name(out, size, (const char *)(g_mem + team + 4), NATION_MAX);
}

/* The suggested name in out, or 0 when the player has no club and no national team. */
static int suggest(char *out, size_t size)
{
    uint32_t slot = (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT);
    uint32_t manager = rd32(g_mem, PLAYER_MANAGER + slot * 0x300u);
    if (!manager) return 0;
    uint32_t club = rd32(g_mem, manager + 0x39);
    char name[NAME_BYTES];
    name[0] = 0;
    if (club) {
        file_name(name, sizeof name, (const char *)(g_mem + club + 0x38), CLUB_MAX);
        if (!name[0]) file_name(name, sizeof name, (const char *)(g_mem + club + 4), CLUB_MAX);
    } else {
        nation_name(name, sizeof name, manager);
    }
    if (!name[0]) return 0;

    int year, month, day;
    win_game_date(&year, &month, &day);
    snprintf(out, size, "%s %04d-%02d-%02d", name, year, month, day);
    return 1;
}

void o_0058f500(void);

/* The file dialog, cdecl (14 arguments). */
RT_WRAP(0058f500, file_dialog)
{
    char name[NAME_BYTES + 16];
    if (rt_arg(5) == NAME_BUFFER && rt_arg(6) == SAVE_ROUTINE && suggest(name, sizeof name)) {
        memcpy(g_mem + NAME_BUFFER, name, strlen(name) + 1);
        fprintf(stderr, "recomp: save name suggested: %s\n", name);
    }
    o_0058f500();
}
