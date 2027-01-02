/* The club records history and the fixtures keep the last 50 seasons (open item 192, 0.7.0, every game). */
#include "win.h"
#include "../rt.h"
#include "../host.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SITE_CLUB_RECORDS 0x00447fd7u   /* the return of the call at 0x447fd2 in 0x447880 */
#define CLUB_SEASONS 0x68u              /* the club entry's count of seasons (s16), from its head at +8 */
#define MAX_NODES 1000000               /* a longer walk is a broken chain */
#define CLUB_RECORDS 0x00ad9dacu        /* the Club_Records object */
#define CLUB_TABLE 0x00ae23b4u          /* the clubs, 0x245 bytes each */
#define CLUB_COUNT 0x00ae235cu
#define CLUB_SIZE 0x245u
#define BUILD_HISTORY_LIST 0x00450d50u  /* thiscall (club, &count): malloc'ed entries of 0x38d bytes, year first */
#define HISTORY_ENTRY 0x38du
#define FREE 0x009452cau                /* cdecl (block) */
#define FIXTURE_YEAR 0x1130u            /* FIXTURE_MANAGER: the year in memory (u16) */
#define SITE_DAY_LOOP 0x005cd25fu       /* the returns of the calls of set_year at 0x5cd25a and 0x5cc923 */
#define SITE_START_DATE 0x005cc928u
#define FIRST_YEAR 1980                 /* load_fixtures reads no year before 1980 (0x5ac3e9: year > 0x7bb) */

void o_0058e340(void);
void o_005aa2d0(void);

int history_trim_seasons(void)
{
    static int keep = -1;
    if (keep < 0) {
        const char *v = getenv("RECOMP_HISTORY_SEASONS");
        char *end = NULL;
        keep = v && *v ? (int)strtol(v, &end, 10) : 50;
        if (v && *v && (*end || keep < 0)) {
            fprintf(stderr, "recomp: RECOMP_HISTORY_SEASONS=%s is not a count of seasons; every season is kept\n", v);
            keep = 0;
        }
        if (keep == 1) keep = 2;
    }
    return keep;
}

static int read_next(int fd, uint32_t node, uint32_t size, int32_t *next)
{
    uint8_t b[4];
    if (host_seek(fd, (int64_t)node + size, SEEK_SET) < 0 || host_read(fd, b, 4) != 4) return 0;
    *next = (int32_t)((uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24);
    return 1;
}

static int write_next(int fd, uint32_t node, uint32_t size, int32_t next)
{
    uint32_t v = (uint32_t)next;
    uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
    return host_seek(fd, (int64_t)node + size, SEEK_SET) >= 0 && host_write(fd, b, 4) == 4;
}

/* The list of FILE_LLIST llist with its head and tail at headp and tailp: before an add, at most keep - 1 nodes stay
 * between the head and the tail, and the others go after the tail. */
static void trim(uint32_t llist, uint32_t headp, uint32_t tailp, int keep)
{
    int32_t head = (int32_t)rd32(g_mem, headp), tail = (int32_t)rd32(g_mem, tailp);
    if (head < 0 || tail < 0) return;
    if ((int16_t)rd16(g_mem, headp + CLUB_SEASONS - 8) < keep) return;     /* fewer seasons than keep: no read */
    const char *name = win_str(rd32(g_mem, llist));
    uint32_t size = rd32(g_mem, llist + 4);
    char host[2048];
    int fd = win_existing_file(name, host, sizeof host) ? host_open(host, O_RDWR, 0) : -1;
    if (fd < 0) {
        fprintf(stderr, "recomp: club records history: cannot open %s; the list is left as it is\n", name);
        return;
    }
    int32_t *nodes = NULL;
    int n = 0, room = 0, ok = 1;
    for (int32_t at = head;;) {
        if (n == room) {
            room = room ? room * 2 : 64;
            int32_t *more = realloc(nodes, sizeof *nodes * (size_t)room);
            if (!more) { ok = 0; break; }
            nodes = more;
        }
        nodes[n++] = at;
        if (at == tail) break;
        if (n >= MAX_NODES || !read_next(fd, (uint32_t)at, size, &at) || at < 0) { ok = 0; break; }
    }
    if (!ok) {
        fprintf(stderr, "recomp: club records history: the list at %d does not reach its tail %d; left as it is\n",
                head, tail);
    } else if (n >= keep) {
        int drop = n - (keep - 1);          /* nodes[0..drop-1] go after the tail; 1 <= drop <= n - 1 */
        int32_t after;
        if (read_next(fd, (uint32_t)tail, size, &after)
            && write_next(fd, (uint32_t)nodes[drop - 1], size, after)
            && write_next(fd, (uint32_t)tail, size, nodes[0]))
            wr32(g_mem, headp, (uint32_t)nodes[drop]);
        else
            fprintf(stderr, "recomp: club records history: a write at the list %d failed; the list may be broken\n",
                    head);
    }
    free(nodes);
    host_close(fd);
}

/* FILE_LLIST::add_node, thiscall (int *head, int *tail, void *data), ret 0xc. */
RT_WRAP(0058e340, file_llist_add_node)
{
    if (match_par_add_node()) return;          /* a match in a worker: the game process adds the node */
    int keep = history_trim_seasons();
    if (keep && rd32(g_mem, cpu.esp) == SITE_CLUB_RECORDS) trim(cpu.ecx, rt_arg(0), rt_arg(1), keep);
    o_0058e340();
}

static void drop_old_fixtures(int year, int keep)
{
    int dropped = 0;
    for (int y = year - keep - 1; y >= FIRST_YEAR; y--) {
        char name[32];
        snprintf(name, sizeof name, "fixtures_%d.tmp", y);
        if (win_delete_file(name)) dropped++;
    }
    if (dropped && getenv("RECOMP_HISTORY_LOG"))
        fprintf(stderr, "recomp: fixtures of %d: %d files of %d or before deleted\n", year, dropped, year - keep - 1);
}

/* FIXTURE_MANAGER::set_year, thiscall (year), ret 4. */
RT_WRAP(005aa2d0, fixture_set_year)
{
    uint32_t site = rd32(g_mem, cpu.esp), manager = cpu.ecx;
    int keep = history_trim_seasons();
    o_005aa2d0();
    if (rt_unwinding || !keep || (site != SITE_DAY_LOOP && site != SITE_START_DATE)) return;
    int year = (int)rd16(g_mem, manager + FIXTURE_YEAR);
    if (year - keep - 1 >= FIRST_YEAR) drop_old_fixtures(year, keep);
}

/* The test of the Club History lists (RECOMP_TEST_CLUB_HISTORY=1), called by testrun.c after its save. */
void history_trim_screen_check(void)
{
    const char *v = getenv("RECOMP_TEST_CLUB_HISTORY");
    if (!v || *v != '1') return;
    uint32_t records = rd32(g_mem, CLUB_RECORDS), table = rd32(g_mem, CLUB_TABLE);
    int clubs = (int)rd32(g_mem, CLUB_COUNT), longest = 0, unordered = 0, failed = 0, with = 0;
    uint32_t esp0 = cpu.esp;
    cpu.esp = (cpu.esp - 16) & ~3u;
    uint32_t count = cpu.esp;
    for (int i = 0; i < clubs; i++) {
        uint32_t args[2] = {table + (uint32_t)i * CLUB_SIZE, count};
        Cpu saved = cpu;
        cpu.ecx = records;
        uint32_t list = rt_callback(BUILD_HISTORY_LIST, 2, args);
        cpu = saved;
        if (rt_unwinding) return;
        if (!list) { failed++; continue; }
        int n = (int)rd32(g_mem, count) - 2;
        if (n > 0) with++;
        if (n > longest) longest = n;
        int way = 0;                    /* the history entries run one way: +1 rising years, -1 falling */
        for (int k = 3; k < n + 2; k++) {
            int a = (int)rd16(g_mem, list + (uint32_t)(k - 1) * HISTORY_ENTRY);
            int b = (int)rd16(g_mem, list + (uint32_t)k * HISTORY_ENTRY);
            int step = b > a ? 1 : b < a ? -1 : 0;
            if (!way) way = step;
            if (!step || step != way) { unordered++; break; }
        }
        uint32_t f[1] = {list};
        rt_callback(FREE, 1, f);
        if (rt_unwinding) return;
    }
    cpu.esp = esp0;
    fprintf(stderr, "recomp: club history lists: %d clubs, %d with seasons, longest %d, not in order %d, failed %d\n",
            clubs, with, longest, unordered, failed);
}
