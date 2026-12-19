/* Researched style marks: the marks, their save part and the people of the database files (style_marks.h). */
#include "style_marks.h"
#include "save_part.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define PART_NAME "bosman_style_marks.dat"
#define PART_VERSION 2u
#define HEAD 16u
#define RECORDS_MAX (1u << 22)      /* a larger count does not come from a database: the part is damaged */
#define LIST_MAX (1u << 20)
#define LIST_HEAD 8u
#define PART_MAX (HEAD + RECORDS_MAX + LIST_HEAD + 4u * LIST_MAX)

const uint8_t style_offsets[STYLE_ATTRS] = {0x0e, 0x13, 0x1b, 0x1f};

static struct {
    uint8_t *marks;                 /* one byte per non-player record; NULL when the game has no marks */
    uint32_t count, source;
    StyleFirstDay *list;            /* the first-day list; NULL when the game has none */
    uint32_t list_n, list_source;
} sm;

static int person_ok(const StyleFirstDay *p)
{
    return p->band < STYLE_BANDS && p->attacking >= 1 && p->attacking <= 20 && p->directness >= 1 &&
           p->directness <= 20 && p->pressing >= 1 && p->pressing <= 20;
}

static void list_reset(void)
{
    free(sm.list);
    sm.list = NULL;
    sm.list_n = sm.list_source = 0;
}

int style_list_set(const StyleFirstDay *list, uint32_t n, uint32_t source)
{
    list_reset();
    if (n > LIST_MAX) n = LIST_MAX;
    sm.list = malloc((n ? n : 1) * sizeof *sm.list);
    if (!sm.list) return 0;
    for (uint32_t i = 0; i < n; i++)
        if (person_ok(&list[i])) sm.list[sm.list_n++] = list[i];
    sm.list_source = sm.list_n ? source : 0;      /* an empty list is no list: a load builds it again */
    return 1;
}

const StyleFirstDay *style_list(uint32_t *n)
{
    *n = sm.list_n;
    return sm.list;
}

uint32_t style_list_source(void) { return sm.list_source; }

uint8_t style_marks_of_row(const uint8_t *row)
{
    uint8_t m = 0;
    for (int b = 0; b < STYLE_ATTRS; b++) {
        int8_t v = (int8_t)row[style_offsets[b]];
        if (v >= 1 && v <= 20) m |= (uint8_t)(1u << b);
    }
    return m;
}

static void marks_reset(void)
{
    free(sm.marks);
    sm.marks = NULL;
    sm.count = sm.source = 0;
}

void style_marks_drop(void) { marks_reset(); }

void style_marks_reset(void)
{
    marks_reset();
    list_reset();
}

int style_marks_start(uint32_t count, uint32_t source)
{
    marks_reset();
    if (count > RECORDS_MAX) return 0;
    sm.marks = calloc(1, count ? count : 1);
    if (!sm.marks) return 0;
    sm.count = count;
    sm.source = source;
    return 1;
}

int style_marks_from_rows(const uint8_t *rows, uint32_t count, size_t stride)
{
    if (!style_marks_start(count, STYLE_FROM_NEW_GAME)) return 0;
    for (uint32_t i = 0; i < count; i++) sm.marks[i] = style_marks_of_row(rows + (size_t)i * stride);
    return 1;
}

uint32_t style_marks_count(void) { return sm.count; }
uint32_t style_marks_source(void) { return sm.source; }
uint8_t style_marks_get(uint32_t record) { return sm.marks && record < sm.count ? sm.marks[record] : 0; }

void style_marks_set(uint32_t record, uint8_t marks)
{
    if (sm.marks && record < sm.count) sm.marks[record] = marks & STYLE_ALL;
}

uint8_t style_marks_clear(uint32_t record)
{
    uint8_t old = style_marks_get(record);
    style_marks_set(record, 0);
    return old;
}

uint32_t style_marks_total(int bit)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < sm.count; i++) n += (sm.marks[i] >> bit) & 1;
    return n;
}

int style_marks_needed(void) { return sm.marks != NULL; }

static uint32_t get32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

int style_marks_write(const char *host)
{
    if (!sm.marks) return 1;
    uint32_t length = HEAD + sm.count + LIST_HEAD + 4u * sm.list_n;
    uint8_t *data = malloc(length);
    if (!data) return 1;
    put32(data, PART_VERSION);
    put32(data + 4, length);
    put32(data + 8, sm.count);
    put32(data + 12, sm.source);
    memcpy(data + HEAD, sm.marks, sm.count);
    uint8_t *l = data + HEAD + sm.count;
    put32(l, sm.list_n);
    put32(l + 4, sm.list_source);
    for (uint32_t i = 0; i < sm.list_n; i++) {
        l[LIST_HEAD + 4 * i] = sm.list[i].band;
        l[LIST_HEAD + 4 * i + 1] = (uint8_t)sm.list[i].attacking;
        l[LIST_HEAD + 4 * i + 2] = (uint8_t)sm.list[i].directness;
        l[LIST_HEAD + 4 * i + 3] = (uint8_t)sm.list[i].pressing;
    }
    int bad = save_part_add(host, PART_NAME, data, length);
    free(data);
    return bad;
}

int style_marks_read(const char *host)
{
    uint8_t *data = NULL;
    uint32_t size = 0;
    style_marks_reset();
    int result = save_part_read(host, PART_NAME, HEAD, PART_MAX, &data, &size);
    if (result != 1) return result;
    uint32_t version = get32(data), length = get32(data + 4), count = get32(data + 8), source = get32(data + 12);
    if (version > PART_VERSION) {                   /* a later build's part: this build takes the database */
        free(data);
        return 0;
    }
    if (version < 1 || length != size || count > RECORDS_MAX ||
        (source != STYLE_FROM_NEW_GAME && source != STYLE_FROM_DATABASE))
        goto damaged;
    if (version == 1 ? length != HEAD + count : length < HEAD + count + LIST_HEAD) goto damaged;
    for (uint32_t i = 0; i < count; i++)
        if (data[HEAD + i] & ~STYLE_ALL) goto damaged;
    StyleFirstDay *list = NULL;
    uint32_t list_n = 0, list_source = 0;
    if (version >= 2) {
        const uint8_t *l = data + HEAD + count;
        list_n = get32(l);
        list_source = get32(l + 4);
        if (list_n > LIST_MAX || length != HEAD + count + LIST_HEAD + 4u * list_n ||
            (list_source != STYLE_FROM_NEW_GAME && list_source != STYLE_FROM_DATABASE && (list_source || list_n)))
            goto damaged;
        list = malloc((list_n ? list_n : 1) * sizeof *list);
        if (!list) goto damaged;
        for (uint32_t i = 0; i < list_n; i++) {
            const uint8_t *q = l + LIST_HEAD + 4 * i;
            list[i] = (StyleFirstDay){q[0], (int8_t)q[1], (int8_t)q[2], (int8_t)q[3]};
            if (!person_ok(&list[i])) {
                free(list);
                goto damaged;
            }
        }
    }
    if (!style_marks_start(count, source) || (list_source && !style_list_set(list, list_n, list_source))) {
        free(list);
        goto damaged;
    }
    free(list);
    memcpy(sm.marks, data + HEAD, count);
    free(data);
    return 1;
damaged:
    free(data);
    style_marks_reset();
    return -1;
}

/* --- The people of the database files --- */

#define T_CLUB 0
#define T_STAFF 6
#define T_NON_PLAYER 9
#define T_FIRST 13
#define T_SECOND 14
#define NAME_ROW 0x3c
#define STAFF_FORMAT1 0x9d          /* the 3.9.68 data: the non-player id at +0x99 */
#define STAFF_FORMAT2 0x6e          /* the other databases: the non-player id at +0x69 */
#define STAFF_CLUB 0x39             /* the club id, -1 none; the same in both formats (tools/seasons/own_db/convert.py) */
#define STAFF_JOB 0x3d              /* 5 manager, 12 player-manager (database_add_staff_to_club 0x53bd10) */
#define CLUB_ROW 0x245              /* club.dat, as the game's club record */
#define CLUB_REPUTATION 0x80

static const uint8_t score_offsets[3] = {0x0e, 0x13, 0x1f};

typedef struct {
    uint64_t key;                   /* of the two names; 0 a free slot */
    int32_t first, second;          /* the name rows */
    int16_t day;
    uint8_t marks;
    int8_t values[3];               /* Attacking +0x0e, Directness +0x13, Pressing +0x1f of the record */
    int32_t next;                   /* the next person of the same key, -1 none */
} Person;

struct StyleDb {
    uint8_t *first, *second;        /* the name rows */
    uint32_t n_first, n_second;
    Person *people;
    uint32_t n;
    int32_t *slots;                 /* hash slots: the first person of a key, -1 free */
    uint32_t n_slots;
    StyleFirstDay *list;            /* the researched managers of clubs (style_db_list) */
    uint32_t list_n;
};


/* The file of the folder by its name, without regard to case, as the game finds its files. */
static uint8_t *read_file(const char *dir, const char *name, long *size)
{
    char path[1400];
    HostDir *d = host_opendir(dir);
    const char *e;
    path[0] = 0;
    while (d && (e = host_readdir(d)))
        if (!strcasecmp(e, name)) { snprintf(path, sizeof path, "%s/%s", dir, e); break; }
    if (d) host_closedir(d);
    if (!path[0]) return NULL;
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    uint8_t *buf = NULL;
    long n = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    if (n >= 0 && fseek(f, 0, SEEK_SET) == 0 && (buf = malloc((size_t)n + 1)) != NULL &&
        fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    *size = buf ? n : 0;
    return buf;
}

/* The file from the folder, else from base (NULL: none), as the game takes a file of the data set folder only when
 * the folder has it (data_dir_swap, files.c). */
static uint8_t *read_either(const char *dir, const char *base, const char *name, long *size)
{
    uint8_t *data = read_file(dir, name, size);
    return data || !base ? data : read_file(base, name, size);
}

static uint64_t fnv(uint64_t h, const uint8_t *s, int n)
{
    for (int i = 0; i < n && s[i]; i++) h = (h ^ s[i]) * 0x100000001b3ull;
    return (h ^ 0xff) * 0x100000001b3ull;
}

static uint64_t name_key(const uint8_t *first, const uint8_t *second)
{
    return fnv(fnv(0xcbf29ce484222325ull, first, STYLE_NAME), second, STYLE_NAME) | 1;
}

static int same_name(const uint8_t *a, const uint8_t *b) { return !strncmp((const char *)a, (const char *)b, STYLE_NAME); }

typedef struct { int32_t count, off, format; char file[52]; } Entry;

/* The rows of a name table: its index entry, else the whole file. */
static uint8_t *name_rows(const char *dir, const char *base, const Entry *e, const char *file, uint32_t *n, char *why, size_t room)
{
    long size = 0;
    uint8_t *data = read_either(dir, base, e->file[0] ? e->file : file, &size);
    if (!data) { snprintf(why, room, "no %s", e->file[0] ? e->file : file); return NULL; }
    int64_t off = e->file[0] ? e->off : 0, count = e->file[0] ? e->count : size / NAME_ROW;
    if (off < 0 || count < 0 || off + count * NAME_ROW > (int64_t)size) {
        snprintf(why, room, "the table of %s runs past its file", file);
        free(data);
        return NULL;
    }
    memmove(data, data + off, (size_t)count * NAME_ROW);
    *n = (uint32_t)count;
    return data;
}

void style_db_free(StyleDb *db)
{
    if (!db) return;
    free(db->first);
    free(db->second);
    free(db->people);
    free(db->slots);
    free(db->list);
    free(db);
}

const StyleFirstDay *style_db_list(const StyleDb *db, uint32_t *n)
{
    *n = db ? db->list_n : 0;
    return db ? db->list : NULL;
}

/* The reputation of each club of club.dat by its id (+0), or NULL; *n the count of ids. */
static int16_t *club_reputations(const char *dir, const char *base, const Entry *e, uint32_t *n)
{
    long size = 0;
    *n = 0;
    if (!e->file[0] || e->count <= 0 || e->off < 0) return NULL;
    uint8_t *data = read_either(dir, base, e->file, &size);
    if (!data || (int64_t)e->off + (int64_t)e->count * CLUB_ROW > (int64_t)size) {
        free(data);
        return NULL;
    }
    int16_t *rep = malloc((size_t)e->count * sizeof *rep);
    uint8_t *have = calloc(1, (size_t)e->count);
    for (int32_t i = 0; rep && have && i < e->count; i++) {
        const uint8_t *r = data + e->off + (size_t)i * CLUB_ROW;
        int32_t id = (int32_t)get32(r);
        if (id < 0 || id >= e->count) continue;
        rep[id] = (int16_t)(r[CLUB_REPUTATION] | r[CLUB_REPUTATION + 1] << 8);
        have[id] = 1;
    }
    for (int32_t i = 0; rep && have && i < e->count; i++)
        if (!have[i]) rep[i] = INT16_MIN;            /* no club of the id */
    if (!have) {
        free(rep);
        rep = NULL;
    }
    free(have);
    free(data);
    if (rep) *n = (uint32_t)e->count;
    return rep;
}

StyleDb *style_db_read(const char *dir, const char *base, char *why, size_t room)
{
    long n_index = 0;
    uint8_t *index = read_either(dir, base, "index.dat", &n_index);
    if (!index) { snprintf(why, room, "no index.dat"); return NULL; }
    Entry e[T_SECOND + 1];
    int16_t *reps = NULL;
    uint32_t n_reps = 0;
    memset(e, 0, sizeof e);
    for (long at = 8; at + 0x43 <= n_index; at += 0x43) {
        int32_t t = (int32_t)get32(index + at + 0x33);
        if (t != T_CLUB && t != T_STAFF && t != T_NON_PLAYER && t != T_FIRST && t != T_SECOND) continue;
        Entry *x = &e[t];
        memcpy(x->file, index + at, 51);
        x->file[51] = 0;
        x->count = (int32_t)get32(index + at + 0x37);
        x->off = (int32_t)get32(index + at + 0x3b);
        x->format = (int32_t)get32(index + at + 0x3f);
    }
    free(index);
    StyleDb *db = calloc(1, sizeof *db);
    uint8_t *staff = NULL, *np = NULL;
    long n_staff = 0, n_np = 0;
    if (!db) { snprintf(why, room, "no memory"); return NULL; }
    if (!e[T_STAFF].file[0] || !e[T_NON_PLAYER].file[0]) { snprintf(why, room, "no staff or non-player table"); goto fail; }
    int64_t size = e[T_STAFF].format == 1 ? STAFF_FORMAT1 : STAFF_FORMAT2;
    staff = read_either(dir, base, e[T_STAFF].file, &n_staff);
    np = !strcasecmp(e[T_NON_PLAYER].file, e[T_STAFF].file) ? NULL : read_either(dir, base, e[T_NON_PLAYER].file, &n_np);
    const uint8_t *np_data = np ? np : staff;
    int64_t np_size = np ? n_np : n_staff;
    if (!staff || !np_data) { snprintf(why, room, "no %s", staff ? e[T_NON_PLAYER].file : e[T_STAFF].file); goto fail; }
    if (e[T_STAFF].count < 0 || e[T_STAFF].off < 0 || e[T_STAFF].off + e[T_STAFF].count * size > (int64_t)n_staff ||
        e[T_NON_PLAYER].count < 0 || e[T_NON_PLAYER].off < 0 ||
        e[T_NON_PLAYER].off + (int64_t)e[T_NON_PLAYER].count * STYLE_ROW > np_size) {
        snprintf(why, room, "a table runs past its file");
        goto fail;
    }
    if (!(db->first = name_rows(dir, base, &e[T_FIRST], "first_names.dat", &db->n_first, why, room)) ||
        !(db->second = name_rows(dir, base, &e[T_SECOND], "second_names.dat", &db->n_second, why, room)))
        goto fail;
    uint32_t people = 0, n_np_rows = (uint32_t)e[T_NON_PLAYER].count;
    db->people = malloc(((size_t)e[T_STAFF].count + 1) * sizeof *db->people);
    db->list = malloc(((size_t)e[T_STAFF].count + 1) * sizeof *db->list);
    reps = club_reputations(dir, base, &e[T_CLUB], &n_reps);
    for (db->n_slots = 1024; db->n_slots < 2u * (uint32_t)e[T_STAFF].count; db->n_slots *= 2) {}
    db->slots = malloc(db->n_slots * sizeof *db->slots);
    if (!db->people || !db->slots || !db->list) { snprintf(why, room, "no memory"); goto fail; }
    memset(db->slots, 0xff, db->n_slots * sizeof *db->slots);
    for (int32_t i = 0; i < e[T_STAFF].count; i++) {
        const uint8_t *r = staff + e[T_STAFF].off + (size_t)i * (size_t)size;
        int32_t link = (int32_t)get32(r + (size == STAFF_FORMAT1 ? 0x99 : 0x69));
        int32_t first = (int32_t)get32(r + 4), second = (int32_t)get32(r + 8);
        if (link < 0 || (uint32_t)link >= n_np_rows) continue;
        const uint8_t *np_row = np_data + e[T_NON_PLAYER].off + (size_t)link * STYLE_ROW;
        int32_t club = (int32_t)get32(r + STAFF_CLUB);
        if ((r[STAFF_JOB] == 5 || r[STAFF_JOB] == 12) && club >= 0 && (uint32_t)club < n_reps &&
            reps[club] != INT16_MIN && (style_marks_of_row(np_row) & 0x0b) == 0x0b)
            db->list[db->list_n++] = (StyleFirstDay){(uint8_t)style_band(reps[club]), (int8_t)np_row[0x0e],
                                                     (int8_t)np_row[0x13], (int8_t)np_row[0x1f]};
        if (first < 0 || second < 0 || (uint32_t)first >= db->n_first || (uint32_t)second >= db->n_second) continue;
        Person *p = &db->people[people];
        p->first = first;
        p->second = second;
        p->day = (int16_t)(r[0x10] | r[0x11] << 8);
        p->marks = style_marks_of_row(np_row);
        for (int k = 0; k < 3; k++) p->values[k] = (int8_t)np_row[score_offsets[k]];
        p->key = name_key(db->first + (size_t)first * NAME_ROW, db->second + (size_t)second * NAME_ROW);
        uint32_t s = (uint32_t)p->key & (db->n_slots - 1);
        while (db->slots[s] >= 0 && db->people[db->slots[s]].key != p->key) s = (s + 1) & (db->n_slots - 1);
        p->next = db->slots[s];
        db->slots[s] = (int32_t)people++;
    }
    db->n = people;
    free(staff);
    free(np);
    free(reps);
    return db;
fail:
    free(staff);
    free(np);
    free(reps);
    style_db_free(db);
    return NULL;
}

uint32_t style_db_people(const StyleDb *db) { return db ? db->n : 0; }

/* The first person of the key's chain, -1 none. */
static int32_t first_of(const StyleDb *db, uint64_t key)
{
    uint32_t s = (uint32_t)key & (db->n_slots - 1);
    while (db->slots[s] >= 0 && db->people[db->slots[s]].key != key) s = (s + 1) & (db->n_slots - 1);
    return db->slots[s];
}

static int is_person(const StyleDb *db, const Person *p, const uint8_t *first, const uint8_t *second)
{
    return same_name(db->first + (size_t)p->first * NAME_ROW, first) &&
           same_name(db->second + (size_t)p->second * NAME_ROW, second);
}

uint8_t style_db_marks(const StyleDb *db, const uint8_t *first, const uint8_t *second, int16_t day, int *found)
{
    *found = 0;
    if (!db || !db->n) return 0;
    uint8_t any = 0, on_day = 0;
    int days = 0;
    for (int32_t i = first_of(db, name_key(first, second)); i >= 0; i = db->people[i].next) {
        const Person *p = &db->people[i];
        if (!is_person(db, p, first, second)) continue;
        ++*found;
        any |= p->marks;
        if (p->day == day) { on_day |= p->marks; days++; }
    }
    return *found == 1 ? any : days ? on_day : any;
}

void style_db_score(const StyleDb *db, const uint8_t *first, const uint8_t *second, int16_t day,
                    const uint8_t *record, StyleDbScore *score)
{
    if (!db || !db->n || !record) return;
    const Person *one = NULL, *on_day = NULL;
    int found = 0, days = 0;
    for (int32_t i = first_of(db, name_key(first, second)); i >= 0; i = db->people[i].next) {
        const Person *p = &db->people[i];
        if (!is_person(db, p, first, second)) continue;
        found++;
        one = p;
        if (p->day == day) { on_day = p; days++; }
    }
    const Person *p = found == 1 ? one : days == 1 ? on_day : NULL;
    if (!p) return;
    for (int k = 0; k < 3; k++)
        if (p->values[k] >= 1 && p->values[k] <= 20) {
            score->compared++;
            score->agree += (int8_t)record[score_offsets[k]] == p->values[k];
        }
}

int style_db_fits(const StyleDbScore *s)
{
    return s->compared >= STYLE_DB_MIN_COMPARED &&
           (uint64_t)s->agree * 100 >= (uint64_t)STYLE_DB_MIN_PERCENT * s->compared;
}

int style_db_better(const StyleDbScore *a, const StyleDbScore *b)
{
    if (!style_db_fits(a)) return 0;
    return !style_db_fits(b) || (uint64_t)a->agree * b->compared > (uint64_t)b->agree * a->compared;
}

int style_db_choose(const StyleDbScore *scores, int n)
{
    int best = -1;
    for (int i = 0; i < n; i++)
        if (style_db_fits(&scores[i]) && (best < 0 || style_db_better(&scores[i], &scores[best]))) best = i;
    return best;
}
