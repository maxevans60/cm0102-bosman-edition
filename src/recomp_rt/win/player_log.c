/* Clean sheets and the last scout ratings: the rows and their save part (player_log.h). */
#include "player_log.h"
#include "save_part.h"

#include <stdlib.h>
#include <string.h>

#define PART_NAME "bosman_player_log.dat"
#define PART_VERSION 1u
#define HEAD 16u
#define ROW 16u
#define PART_MAX (1u << 26)
#define PLAYER_MAX (1u << 20)      /* a larger id does not come from the game: the part is damaged */

typedef struct { uint32_t player, club; uint16_t season, minutes; uint8_t count, counted, category, apps; } SheetRow;

static struct {
    uint16_t *now;                 /* PLAYER_LOG_CATEGORIES counts for each player id: the clean sheets, the counted
                                    * appearances * 256; 0 not counted. */
    uint32_t players;
    SheetRow *sheets;
    uint32_t sheet_n, sheet_room;
    ScoutRating *scouts;
    uint32_t scout_n, scout_room;
    uint8_t *raw;                  /* the whole part of a later version */
    uint32_t raw_size;
} lg;

void player_log_reset(void)
{
    free(lg.now);
    free(lg.sheets);
    free(lg.scouts);
    free(lg.raw);
    memset(&lg, 0, sizeof lg);
}

/* Room for one more element; 0 when there is no memory. */
static int grow(void **rows, uint32_t n, uint32_t *room, size_t size)
{
    if (n < *room) return 1;
    uint32_t want = *room ? *room * 2 : 256;
    void *p = realloc(*rows, want * size);
    if (!p) return 0;
    *rows = p;
    *room = want;
    return 1;
}

static uint16_t *slot(uint32_t player, int category)
{
    if (category < 1 || category > PLAYER_LOG_CATEGORIES || player >= lg.players) return NULL;
    return lg.now + (size_t)player * PLAYER_LOG_CATEGORIES + (category - 1);
}

static int now_set(uint32_t player, int category, uint32_t stored)
{
    if (category < 1 || category > PLAYER_LOG_CATEGORIES || player >= PLAYER_MAX) return 0;
    if (player >= lg.players) {
        uint32_t want = player + 4096;
        uint16_t *p = realloc(lg.now, (size_t)want * PLAYER_LOG_CATEGORIES * sizeof *p);
        if (!p) return 0;
        memset(p + (size_t)lg.players * PLAYER_LOG_CATEGORIES, 0,
               (size_t)(want - lg.players) * PLAYER_LOG_CATEGORIES * sizeof *p);
        lg.now = p;
        lg.players = want;
    }
    *slot(player, category) = (uint16_t)stored;
    return 1;
}

static int sheet_add(const SheetRow *r)
{
    if (!grow((void **)&lg.sheets, lg.sheet_n, &lg.sheet_room, sizeof *r)) return 0;
    lg.sheets[lg.sheet_n++] = *r;
    return 1;
}

uint32_t clean_sheet_counted(uint32_t player, int category)
{
    uint16_t *p = slot(player, category);
    return p ? *p >> 8 : 0;
}

static uint32_t clean_of(uint32_t player, int category)
{
    uint16_t *p = slot(player, category);
    return p ? *p & 0xff : 0;
}

int32_t clean_sheet_now(uint32_t player, int category, uint32_t apps)
{
    return clean_sheet_counted(player, category) < (apps & 0xff) ? -1 : (int32_t)clean_of(player, category);
}

void clean_sheet_match(uint32_t player, int category, int clean)
{
    if (lg.raw) return;
    uint32_t n = clean_of(player, category) + (clean != 0), counted = clean_sheet_counted(player, category) + 1;
    now_set(player, category, (n > 255 ? 255 : n) | (counted > 255 ? 255 : counted) << 8);
}

void clean_sheet_archive(uint32_t player, int category, uint32_t season, uint32_t club, uint32_t apps,
                         uint32_t minutes)
{
    uint16_t *p = slot(player, category);
    if (!p || !*p) return;
    SheetRow r = {player, club, (uint16_t)season, (uint16_t)minutes, (uint8_t)*p, (uint8_t)(*p >> 8), (uint8_t)category, (uint8_t)apps};
    if (sheet_add(&r)) *p = 0;
}

int32_t clean_sheet_history(uint32_t player, int category, uint32_t season, uint32_t club, uint32_t apps,
                            uint32_t minutes, const CleanSheetLive *live)
{
    uint32_t sum = 0, all = 0;
    int joined = 0, missing = 0;
    for (uint32_t i = 0; i <= lg.sheet_n; i++) {
        CleanSheetLive c;
        if (i < lg.sheet_n) {
            const SheetRow *r = &lg.sheets[i];
            if (r->player != player || r->category != category || r->season != season || r->club != club) continue;
            c = (CleanSheetLive){r->apps, r->minutes, r->counted < r->apps ? -1 : (int32_t)r->count};
        } else {
            if (!live) continue;
            c = *live;
        }
        if ((uint16_t)c.minutes == (uint16_t)minutes) {
            if ((uint8_t)c.apps == (uint8_t)apps) return c.count;
            joined = 1;
        }
        missing |= c.count < 0;
        sum += c.count < 0 ? 0 : (uint32_t)c.count;
        all += c.apps;
    }
    return joined && !missing && (uint8_t)all == (uint8_t)apps ? (int32_t)sum : -1;
}

const ScoutRating *scout_rating_get(uint32_t manager, uint32_t staff)
{
    for (uint32_t i = 0; i < lg.scout_n; i++)
        if (lg.scouts[i].staff == staff && lg.scouts[i].manager == manager) return &lg.scouts[i];
    return NULL;
}

void scout_rating_set(const ScoutRating *r)
{
    if (lg.raw) return;
    ScoutRating *old = (ScoutRating *)scout_rating_get(r->manager, r->staff);
    if (old) *old = *r;
    else if (grow((void **)&lg.scouts, lg.scout_n, &lg.scout_room, sizeof *r)) lg.scouts[lg.scout_n++] = *r;
}

void player_log_forget(uint32_t player, uint32_t staff)
{
    for (int c = 1; c <= PLAYER_LOG_CATEGORIES; c++) {
        uint16_t *p = slot(player, c);
        if (p) *p = 0;
    }
    uint32_t n = 0;
    for (uint32_t i = 0; i < lg.sheet_n; i++)
        if (lg.sheets[i].player != player) lg.sheets[n++] = lg.sheets[i];
    lg.sheet_n = n;
    n = 0;
    for (uint32_t i = 0; i < lg.scout_n; i++)
        if (lg.scouts[i].staff != staff) lg.scouts[n++] = lg.scouts[i];
    lg.scout_n = n;
}

void player_log_forget_manager(uint32_t manager)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < lg.scout_n; i++)
        if ((lg.scouts[i].manager & 0x7fffffffu) != manager) lg.scouts[n++] = lg.scouts[i];
    lg.scout_n = n;
}

static uint32_t now_rows(void)
{
    uint32_t n = 0;
    for (size_t i = 0; i < (size_t)lg.players * PLAYER_LOG_CATEGORIES; i++) n += lg.now[i] != 0;
    return n;
}

int player_log_needed(void) { return lg.sheet_n || lg.scout_n || lg.raw || now_rows(); }

static uint32_t get16(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static uint32_t get32(const uint8_t *p) { return get16(p) | get16(p + 2) << 16; }
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v); put16(p + 2, v >> 16); }

static uint8_t *put_sheet(uint8_t *p, const SheetRow *r)
{
    put32(p, r->player);
    put32(p + 4, r->club);
    put16(p + 8, r->season);
    p[10] = r->category;
    p[11] = r->apps;
    put16(p + 12, r->minutes);
    p[14] = r->count;
    p[15] = r->counted;
    return p + ROW;
}

int player_log_write(const char *host)
{
    if (lg.raw) return save_part_add(host, PART_NAME, lg.raw, lg.raw_size);
    uint32_t sheets = lg.sheet_n + now_rows();
    uint64_t length = HEAD + (uint64_t)ROW * ((uint64_t)sheets + lg.scout_n);
    if (length > PART_MAX) return 1;
    uint8_t *data = calloc(1, (size_t)length), *p = data;
    if (!data) return 1;
    put32(p, PART_VERSION);
    put32(p + 4, (uint32_t)length);
    put32(p + 8, sheets);
    put32(p + 12, lg.scout_n);
    p += HEAD;
    for (uint32_t i = 0; i < lg.sheet_n; i++) p = put_sheet(p, &lg.sheets[i]);
    for (uint32_t i = 0; i < lg.players; i++)
        for (int c = 1; c <= PLAYER_LOG_CATEGORIES; c++) {
            SheetRow r = {i, 0, 0, 0, (uint8_t)clean_of(i, c), (uint8_t)clean_sheet_counted(i, c), (uint8_t)c, 0};
            if (r.counted) p = put_sheet(p, &r);
        }
    for (uint32_t i = 0; i < lg.scout_n; i++, p += ROW) {
        const ScoutRating *r = &lg.scouts[i];
        put32(p, r->manager);
        put32(p + 4, r->staff);
        put16(p + 8, r->day);
        put16(p + 10, r->year);
        p[12] = r->ability;
        p[13] = r->potential;
    }
    int bad = save_part_add(host, PART_NAME, data, (uint32_t)length);
    free(data);
    return bad;
}

int player_log_read(const char *host)
{
    uint8_t *data = NULL;
    uint32_t size = 0;
    player_log_reset();
    int result = save_part_read(host, PART_NAME, HEAD, PART_MAX, &data, &size);
    if (result != 1) return result;
    uint32_t length = get32(data + 4), sheets = get32(data + 8), scouts = get32(data + 12);
    uint64_t rows = HEAD + (uint64_t)ROW * ((uint64_t)sheets + scouts);
    uint32_t version = get32(data);
    if (version < 1 || length < HEAD || length > size) goto damaged;
    if (version > PART_VERSION) {
        lg.raw = data;
        lg.raw_size = size;
        return 1;
    }
    if (rows != length) goto damaged;
    const uint8_t *p = data + HEAD;
    for (uint32_t i = 0; i < sheets; i++, p += ROW) {
        SheetRow r = {get32(p), get32(p + 4), (uint16_t)get16(p + 8), (uint16_t)get16(p + 12),
                      p[14], p[15], p[10], p[11]};
        if (r.category < 1 || r.category > PLAYER_LOG_CATEGORIES || r.player >= PLAYER_MAX || !r.counted || r.count > r.counted)
            goto damaged;
        if (!(r.season ? sheet_add(&r) : now_set(r.player, r.category, r.count | (uint32_t)r.counted << 8))) goto damaged;
    }
    for (uint32_t i = 0; i < scouts; i++, p += ROW) {
        ScoutRating r = {get32(p), get32(p + 4), (uint16_t)get16(p + 8), (uint16_t)get16(p + 10), p[12], p[13]};
        if (r.ability > 5 || r.potential > 5) goto damaged;
        if (!grow((void **)&lg.scouts, lg.scout_n, &lg.scout_room, sizeof r)) goto damaged;
        lg.scouts[lg.scout_n++] = r;
    }
    free(data);
    return 1;
damaged:
    free(data);
    player_log_reset();
    return -1;
}
