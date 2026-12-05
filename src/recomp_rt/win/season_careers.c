/* Careers a season behind and joined dates from the careers: season_careers.h.
 *
 * Memory after the load 0x528540 and the id pass 0x5315a0 (include/database.h):
 *   staff          rows at [0xae23bc], 0x6e bytes, count [0xae2364]; +0 id, +0x39 club (a pointer), +0x3e the date
 *                  joined (s16 day of the year, u16 year)
 *   clubs          rows at [0xae23b4], 0x245 bytes, count [0xae235c] (clubs, then national sides); +0 id
 *   staff history  rows at [0xae23cc], 0x11 bytes, count [0xae2374]; +0 id, +4 the staff row (a pointer), +8 u16 year,
 *                  +0xa the club (a pointer, 0 for none), +0xe on loan, +0xf appearances, +0x10 goals
 * The game builds its player histories from this table at the creation (step 13 of the game creation,
 * docs/research/2026-10-14-game-creation-inventory.md): after that the rows no longer point at the staff rows. */
#include "win.h"
#include "season.h"
#include "season_careers.h"
#include "season_dates.h"
#include "../rt_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_PTR 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define CLUBS_PTR 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define CAREERS_PTR 0xae23ccu
#define CAREERS_COUNT 0xae2374u
#define CAREER_SIZE 0x11u
#define MAX_ID 4000000u

/* The state to give back: the career block of the load and the joined years that changed. */
static uint32_t old_block, old_count, new_block;
static int applied;
typedef struct { uint32_t at; uint16_t year; } Joined;
static Joined *joined;
static size_t joined_n, joined_cap;

static const SeasonCareerTable *table_for(const char *name)
{
    for (int i = 0; name && i < season_careers_tables_count; i++)
        if (!strcmp(season_careers_tables[i].db, name)) return &season_careers_tables[i];
    return NULL;
}

/* Pointers by id of a table of `n` rows of `size` bytes at `base`: out[id] = row, 0 for none. */
static uint32_t *by_id(uint32_t base, uint32_t n, uint32_t size, uint32_t *max)
{
    uint32_t top = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t id = rd32(g_mem, base + i * size);
        if (id < MAX_ID && id + 1 > top) top = id + 1;
    }
    uint32_t *out = calloc((size_t)top + 1, sizeof *out);
    if (!out) rt_fatal("season careers: no memory");
    for (uint32_t i = 0; i < n; i++) {
        uint32_t id = rd32(g_mem, base + i * size);
        if (id < top && !out[id]) out[id] = base + i * size;
    }
    *max = top;
    return out;
}

/* The careers of the table: a new block with every row of the load whose person the table does not hold, then the
 * rows of the table. Returns the people written. */
static uint32_t write_careers(const SeasonCareerTable *t, int N)
{
    uint32_t staff = rd32(g_mem, STAFF_PTR), n_staff = rd32(g_mem, STAFF_COUNT);
    uint32_t clubs = rd32(g_mem, CLUBS_PTR), n_clubs = rd32(g_mem, CLUB_COUNT);
    uint32_t hist = rd32(g_mem, CAREERS_PTR), n_hist = rd32(g_mem, CAREERS_COUNT);
    if (!staff || !clubs || !hist || !n_hist) return 0;
    uint32_t max_staff, max_club;
    uint32_t *staff_of = by_id(staff, n_staff, STAFF_SIZE, &max_staff);
    uint32_t *club_of = by_id(clubs, n_clubs, CLUB_SIZE, &max_club);
    /* The staff rows that the table rebuilds (1 = in the table, found in memory). */
    uint8_t *mark = calloc((size_t)n_staff + 1, 1);
    if (!mark) rt_fatal("season careers: no memory");
    uint32_t people = 0, add = 0;
    for (uint32_t k = 0; k < t->n_people; k++) {
        uint32_t id = (uint32_t)t->people[k].staff, s = id < max_staff ? staff_of[id] : 0;
        if (!s) continue;
        mark[(s - staff) / STAFF_SIZE] = 1;
        people++;
        add += t->people[k].count;
    }
    uint32_t keep = 0;
    for (uint32_t i = 0; i < n_hist; i++) {
        uint32_t who = rd32(g_mem, hist + i * CAREER_SIZE + 4);
        int mine = who >= staff && (who - staff) % STAFF_SIZE == 0 && (who - staff) / STAFF_SIZE < n_staff &&
                   mark[(who - staff) / STAFF_SIZE];
        keep += !mine;
    }
    uint32_t total = keep + add, block = rt_alloc_zero(total * CAREER_SIZE);
    if (!block) {
        fprintf(stderr, "recomp: season careers: no room for %u career rows: the careers stay\n", total);
        free(staff_of), free(club_of), free(mark);
        return 0;
    }
    uint32_t at = 0;
    for (uint32_t i = 0; i < n_hist; i++) {
        uint32_t r = hist + i * CAREER_SIZE, who = rd32(g_mem, r + 4);
        if (who >= staff && (who - staff) % STAFF_SIZE == 0 && (who - staff) / STAFF_SIZE < n_staff &&
            mark[(who - staff) / STAFF_SIZE])
            continue;
        memcpy(g_mem + block + at * CAREER_SIZE, g_mem + r, CAREER_SIZE);
        wr32(g_mem, block + at * CAREER_SIZE, at);
        at++;
    }
    int e = N - t->season;          /* a game in another season moves the whole database by N - D */
    uint32_t lost_clubs = 0;
    for (uint32_t k = 0; k < t->n_people; k++) {
        const SeasonCareerPerson *p = &t->people[k];
        uint32_t id = (uint32_t)p->staff, s = id < max_staff ? staff_of[id] : 0;
        if (!s) continue;
        for (uint32_t j = 0; j < p->count; j++) {
            const SeasonCareerRow *x = &t->rows[p->first + j];
            uint32_t r = block + at * CAREER_SIZE, c = 0;
            if (x->club >= 0) {
                c = (uint32_t)x->club < max_club ? club_of[x->club] : 0;
                lost_clubs += !c;
            }
            wr32(g_mem, r, at);
            wr32(g_mem, r + 4, s);
            wr16(g_mem, r + 8, (uint32_t)(x->year + e));
            wr32(g_mem, r + 0xa, c);
            g_mem[r + 0xe] = x->loan;
            g_mem[r + 0xf] = x->apps;
            g_mem[r + 0x10] = x->goals;
            at++;
        }
    }
    old_block = hist, old_count = n_hist, new_block = block;
    wr32(g_mem, CAREERS_PTR, block);
    wr32(g_mem, CAREERS_COUNT, at);
    fprintf(stderr, "recomp: season careers: %s in %d: %u careers from the table (%u rows, %u clubs not found), "
                    "%u rows of the load kept, %u rows in the table\n", t->db, N, people, add, lost_clubs, keep, at);
    free(staff_of), free(club_of), free(mark);
    return people;
}

static void save_joined(uint32_t at)
{
    if (joined_n == joined_cap) {
        size_t cap = joined_cap ? joined_cap * 2 : 4096;
        Joined *m = realloc(joined, cap * sizeof *m);
        if (!m) rt_fatal("season careers: no memory");
        joined = m, joined_cap = cap;
    }
    joined[joined_n].at = at;
    joined[joined_n++].year = (uint16_t)rd16(g_mem, at);
}

/* 1 when the joined dates of the database are the Update Team's stand-in (day 200 or 201 of 2000 for almost
 * everyone, so the joined shift is the contract shift; docs/research/2026-10-17-season-date-shifts.md, "Joined").
 * Not our own Summer databases, whose joined dates are real. */
static int stand_in_joined(const char *name)
{
    const SeasonDateShifts *s = season_dates_for(name);
    return s && strncmp(name, "Summer", 6) && s->joined > 0 && s->joined == s->contract;
}

typedef struct { uint32_t staff; uint16_t year; uint32_t club; uint8_t loan; } Row;

static int by_staff_year(const void *a, const void *b)
{
    const Row *x = a, *y = b;
    if (x->staff != y->staff) return x->staff < y->staff ? -1 : 1;
    return (x->year > y->year) - (x->year < y->year);
}

/* The joined year of each person at a club whose joined year is the stand-in (N - 1 or later): the first season of
 * the last run of his career rows at that club, when his newest row (not on loan) is at that club. */
static uint32_t joined_from_careers(int N)
{
    uint32_t staff = rd32(g_mem, STAFF_PTR), n_staff = rd32(g_mem, STAFF_COUNT);
    uint32_t hist = rd32(g_mem, CAREERS_PTR), n_hist = rd32(g_mem, CAREERS_COUNT);
    if (!staff || !hist || !n_hist) return 0;
    Row *rows = malloc((size_t)n_hist * sizeof *rows);
    if (!rows) rt_fatal("season careers: no memory");
    uint32_t n = 0;
    for (uint32_t i = 0; i < n_hist; i++) {
        uint32_t r = hist + i * CAREER_SIZE, who = rd32(g_mem, r + 4);
        if (who < staff || (who - staff) % STAFF_SIZE || (who - staff) / STAFF_SIZE >= n_staff) continue;
        rows[n++] = (Row){who, (uint16_t)rd16(g_mem, r + 8), rd32(g_mem, r + 0xa), g_mem[r + 0xe]};
    }
    qsort(rows, n, sizeof *rows, by_staff_year);
    uint32_t changed = 0;
    for (uint32_t i = 0; i < n; ) {
        uint32_t j = i;
        while (j < n && rows[j].staff == rows[i].staff) j++;
        uint32_t s = rows[i].staff, club = rd32(g_mem, s + 0x39);
        uint32_t at = s + 0x3e + 2;
        int now = (int)rd16(g_mem, at);
        /* the newest row not on loan, then back while the rows (not on loan) stay at the club */
        int k = (int)j - 1;
        while (k >= (int)i && rows[k].loan) k--;
        if (club && now >= N - 1 && k >= (int)i && rows[k].club == club) {
            int first = rows[k].year;
            for (int m = k - 1; m >= (int)i; m--) {
                if (rows[m].loan) continue;
                if (rows[m].club != club) break;
                first = rows[m].year;
            }
            if (first < now && first > 1900) {
                save_joined(at);
                wr16(g_mem, at, (uint32_t)first);
                changed++;
            }
        }
        i = j;
    }
    free(rows);
    return changed;
}

void season_careers_apply(const char *name, int N)
{
    if (!season_code_on() || !name || N == SEASON_FIRST_YEAR || applied || rt_unwinding) return;
    const char *off = getenv("RECOMP_SEASON_CAREERS");     /* test switch: off, or "careers" / "joined" alone */
    if (off && !strcmp(off, "off")) return;
    applied = 1;
    const SeasonCareerTable *t = table_for(name);
    if (t && (!off || !strcmp(off, "careers"))) write_careers(t, N);
    if (stand_in_joined(name) && (!off || !strcmp(off, "joined")))
        fprintf(stderr, "recomp: season careers: %s in %d: %u joined years from the careers\n", name, N,
                joined_from_careers(N));
}

void season_careers_undo(void)
{
    if (!applied) return;
    while (joined_n) {
        Joined *j = &joined[--joined_n];
        wr16(g_mem, j->at, j->year);
    }
    if (new_block && rd32(g_mem, CAREERS_PTR) == new_block) {
        wr32(g_mem, CAREERS_PTR, old_block);
        wr32(g_mem, CAREERS_COUNT, old_count);
        rt_free(new_block);
    }
    old_block = old_count = new_block = 0;
    applied = 0;
}

void season_careers_forget(void)
{
    /* The new load replaced the table pointer. The block of the old load stays allocated (about 5 MB once per extra
     * load): whether the loader frees a table through another pointer is not known, so it is never freed here. */
    old_block = old_count = new_block = 0;
    joined_n = 0;
    applied = 0;
}
