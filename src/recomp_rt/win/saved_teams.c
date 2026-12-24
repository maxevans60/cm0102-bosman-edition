/* Saved teams (0.8.7, issue 67, option saved_teams). Research: docs/research/2026-12-15-squad-tactics-screens.md.
 *
 * A saved team is the eleven and the substitutes of a club's selection (the 20 slots of its record in the store
 * [0xde1d08], 0x8982b0) under a name. The teams live in memory and in a file next to the save ("<save>.teams",
 * saved_teams_file.h): the load of a game reads it (season.c load_game), each save writes it (season.c save_game).
 * The save file does not change.
 *
 * Where: with the option on, the Assistant drop-down of the human's own squad screen (assistant.c) and the Tactics menu
 * of the tactics screen (outside a match, when the screen can change the team) get "Save team..." and one "Load <name>"
 * item for each saved team of that club and team. "Save team..." opens a box with a name field, Save and Cancel, and a
 * Delete button for each saved team. A save under a name that exists replaces that team.
 *
 * Load: a saved player who has left the squad, or who cannot play the next match (injured, away with a national team,
 * banned, on loan or not allowed by the competition's rules, the tests of Best XI, picker.c), is skipped. The assistant
 * fills his place by the rule of Pick best team (picker_fill) from the players not in the team. When a place changed,
 * a box lists the places and the players. The selection is then stored with the calls of a hand pick on the squad
 * screen: 0x896fe0 (club, team, 0, 1) drops the Clear Squad undo entry and (club, team, 0, 0) empties the 20 slots,
 * then 0x896a90 sets each filled slot. A hand pick's slot writes drop the undo entry too (0x896b9c), and no hand pick
 * touches the playmakers, the set piece takers or the penalty order (research sections 1 and 4), so a load writes
 * none of them. The same slots by hand give the same record. The captain is saved as his slot: when the same player
 * is in that slot after the load, set_captain 0x897880 (which only writes record +0x52) makes him captain again, and
 * on the tactics screen the screen's copy +0x4a20 gets him too, as its Ok writes the copy back (0x8a819f). When he
 * is skipped, the game's captain stays and the box says so. The record has no vice captain.
 *
 * Same game (Q152): the texts of the items and of the box are in runtime memory (win_static_alloc). The box, the load
 * and its fixture search take their game memory from the zone (heap.c, saved_teams_zone_time), as the Options box
 * does, so the game's heap is as before. The daily fitness update does not run during the load (picker.c). */
#include "win.h"
#include "turkish.h"
#include "options.h"
#include "saved_teams_file.h"
#include "../host.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#define SCREENS 0xb74450u
#define PUSH 0x7fe600u              /* thiscall on S (build, input, flag, leave, exit) */
#define NODE_SLOT 0x7ff010u         /* thiscall on S (slot) */
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define BACKGROUND_OFF 0x41c0d0u
#define COLOUR 0x5e4800u
#define BOX_TEXT 0x803fd0u
#define AREA_CREATE 0x55fba0u
#define WIDGET_CREATE 0x55f990u
#define CELL_BUTTON 0x8040a0u
#define DISPLAYS 0xb74c4cu
#define PLAYER_SLOT 0xb77c7au
#define WIDGETS 0xba95eu            /* Display + this + w * 0x18c: the widget; +8 the id, +0x48 the data */
#define WIDGET_SIZE 0x18cu
#define TEXT_TITLE 0xaebdeau
#define TEXT_LIGHT 0xae3154u
#define FIELD_COLOUR 0xaebe04u
#define BUTTON_COLOUR 0xae317eu
#define BUTTON_TEXT 0xae3184u
#define POPUP_COLOUR 0xae31aau
#define ITEM_HIGHLIGHT 0xaebdecu
#define ITEM_TEXT 0xaebdeau

#define STORE 0xde1d08u             /* the selection store: this of 0x8982b0, 0x896fe0, 0x896a90 */
#define RECORD_INDEX 0x8982b0u      /* (club, team): the record index of the club's selection */
#define RECORDS 0x601u              /* store: the records, 0x91 bytes each; slots at +2 */
#define RECORD_SIZE 0x91u
#define CLEAR 0x896fe0u
#define SET 0x896a90u
#define SET_CAPTAIN 0x897880u      /* thiscall on the store (club, staff, team): writes record +0x52 */
#define CAPTAIN 0x52u             /* record: the captain's staff id */
#define SCREEN_CAPTAIN 0x4a20u    /* tactics screen: its copy of the captain's staff id */
#define STAFF_COUNT 0xae2364u
#define SQUAD 0xd7u                 /* club: 50 staff pointers */
#define PLAYER_DATA 0x61u

#define REBUILD 0xfffffff5u         /* -0xb: the screen loop builds the screen again */
#define NEW_SCREEN 0xfffffffcu      /* -4: build the screen on top, after a push */
#define CLOSE 0xfffffff7u           /* -9 */

/* Ids that the original does not use (TEAMS_ID in win.h). The update notice uses 0x7d90 to 0x7d93 on its own screen. */
#define FIELD_ID 0x7d91u
#define SAVE_ID 0x7d92u
#define CANCEL_ID 0x7d93u
#define DELETE_ID 0x7d94u           /* data: the index of the team */
#define OK_ID 0x7d95u
#define NAME_MAX (ST_NAME - 1)
#define LINES 22

static SavedTeams teams;
static uint32_t scratch, field;     /* runtime memory: a text, and the field's buffer */
static uint32_t item_text[ST_CLUB + 1];
static uint32_t build_addr;
static int busy;                    /* a push, a load or a save of the runtime runs: zone time */
static int store_calls;             /* the store calls of a load run on the game heap, as a hand pick */
static int mode;                    /* the box: 1 save, 2 the changed places */
static uint32_t box_club, box_team;
static char lines[LINES][96];
static int line_count;

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static void memory(void)
{
    if (scratch) return;
    scratch = win_static_alloc(0x100);
    field = win_static_alloc(ST_NAME + 8);
    for (int i = 0; i <= ST_CLUB; i++) item_text[i] = win_static_alloc(ST_NAME + 16);
}

static uint32_t text(const char *s)
{
    memory();
    win_put_str(scratch, s, 0x100);
    return scratch;
}

/* --- Files: the teams follow the game. --- */

void saved_teams_reset(void) { memset(&teams, 0, sizeof teams); }

/* After a load of a game from host (the save file, a host path). */
void saved_teams_game_loaded(const char *host)
{
    saved_teams_reset();
    char path[2100];
    if (!host || !st_path(host, path, sizeof path)) return;
    FILE *f = host_fopen(path, "r");
    if (!f) return;
    int bad = st_read(f, &teams);
    fclose(f);
    fprintf(stderr, "recomp: saved teams: %d read from %s%s\n", teams.n, path, bad ? " (some lines skipped)" : "");
}

/* After a save of the game to host. With no team, an old file of that save goes. */
void saved_teams_game_saved(const char *host)
{
    char path[2100], tmp[2120];
    if (!host || !st_path(host, path, sizeof path)) return;
    if (!teams.n) {
        if (!host_unlink(path)) fprintf(stderr, "recomp: saved teams: %s removed\n", path);
        return;
    }
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = host_fopen(tmp, "w");
    if (!f) {
        fprintf(stderr, "cm0102_recomp: the saved teams could not be written to %s (%s).\n", tmp, strerror(errno));
        return;
    }
    st_write(f, &teams);
    int bad = ferror(f);
    if (fclose(f) || bad || host_replace(tmp, path)) {
        fprintf(stderr, "cm0102_recomp: the saved teams could not be written to %s.\n", path);
        host_unlink(tmp);
        return;
    }
    fprintf(stderr, "recomp: saved teams: %d written to %s\n", teams.n, path);
}

/* --- The selection. --- */

static uint32_t record(uint32_t club, uint32_t team)
{
    uint32_t store = rd32(g_mem, STORE);
    if (!store || !club) return 0;
    uint32_t a[2] = {club, team};
    int32_t index = (int16_t)call_this(RECORD_INDEX, store, 2, a);
    if (index < 0) return 0;
    return rd32(g_mem, store + RECORDS) + (uint32_t)index * RECORD_SIZE;
}

/* The staff record of id in the club's squad (reserves too), or 0: a player who left. */
static uint32_t squad_staff(uint32_t club, int32_t id)
{
    if (id < 0 || (uint32_t)id >= rd32(g_mem, STAFF_COUNT)) return 0;
    for (uint32_t i = 0; i < 50; i++) {
        uint32_t staff = rd32(g_mem, club + SQUAD + 4 * i);
        if (staff && rd32(g_mem, staff) == (uint32_t)id && rd32(g_mem, staff + PLAYER_DATA)) return staff;
    }
    return 0;
}

static void staff_name(uint32_t staff, char *out, size_t size)
{
    out[0] = 0;
    if (!staff) return;
    staff = turkish_person_record(staff);
    uint32_t common = rd32(g_mem, staff + 0xc), first = rd32(g_mem, staff + 4), second = rd32(g_mem, staff + 8);
    if (common && rd8(g_mem, common)) snprintf(out, size, "%s", win_str(common));
    else if (first && second) snprintf(out, size, "%s %s", win_str(first), win_str(second));
    else if (second) snprintf(out, size, "%s", win_str(second));
}

/* The place of a slot, for the message: the active tactic's position for the eleven, "Sub n" after. */
static void place_name(uint32_t club, int slot, char *out, size_t size)
{
    if (slot >= ST_ELEVEN) {
        snprintf(out, size, "Sub %d", slot - ST_ELEVEN + 1);
        return;
    }
    uint32_t manager = rd32(g_mem, club + 0xcf), m[1] = {manager};
    uint32_t tactic = manager ? call_this(0x5fbd00u, rd32(g_mem, 0xb63c98u), 1, m) : 0;
    uint16_t mask = tactic ? rd16(g_mem, tactic + 0x12d + 2 * (uint32_t)slot) : 0;
    const char *pos = mask & 1 ? "GK" : mask & 2 ? "SW" : mask & 4 ? "D" : mask & 8 ? "DM" : mask & 0x10 ? "M"
                    : mask & 0x20 ? "AM" : mask & 0x40 ? "F" : "";
    const char *side = mask & 1 ? "" : mask & 0x80 ? "L" : mask & 0x800 ? "R" : mask & 0x700 ? "C" : "";
    if (*pos) snprintf(out, size, "%s%s", turkish_position(pos), turkish_position(side));
    else snprintf(out, size, "Place %d", slot + 1);
}

/* The English text, or in a Turkish game the Turkish one (game bytes: \x90 is the dotless i, \xa4 the s with cedilla).
 * The notes of a loaded team are put together here from parts, so the screen table cannot translate them. */
static const char *say(const char *english, const char *turkish)
{
    return turkish_screen_shown() ? turkish : english;
}

static const char *reason_of(int cannot)
{
    return cannot == 1 ? say("is injured", "sakat")
         : cannot == 2 ? say("is away with his national team", "milli tak\x90mda")
         : cannot == 3 ? say("cannot play the next match", "sonraki ma\xe7ta oynayamaz")
         : say("has left the squad", "kadrodan ayr\x90ld\x90");
}

/* Saves the club's selection under name. Returns the index, or -1 when full. */
static int save_current(uint32_t club, uint32_t team, const char *name)
{
    uint32_t rec = record(club, team);
    if (!rec) return -1;
    SavedTeam t;
    memset(&t, 0, sizeof t);
    st_clean_name(name, t.name);
    t.club = (int32_t)rd32(g_mem, club);
    t.team = (int32_t)team;
    t.captain = -1;
    uint32_t count = rd32(g_mem, STAFF_COUNT);
    int32_t captain = (int32_t)rd32(g_mem, rec + CAPTAIN);
    for (int s = 0; s < ST_SLOTS; s++) {
        int32_t id = (int32_t)rd32(g_mem, rec + 2 + 4 * (uint32_t)s);
        t.staff[s] = id >= 0 && (uint32_t)id < count ? id : -1;     /* a virtual player is not kept */
        if (t.staff[s] >= 0 && t.staff[s] == captain && t.captain < 0) t.captain = s;
    }
    int i = st_put(&teams, &t);
    fprintf(stderr, "recomp: saved teams: \"%s\" saved for club %d team %u (%d)\n", t.name, (int)t.club, team, i);
    return i;
}

/* Loads team i into the club's selection. Writes the changed places into lines; returns their count. screen: the
 * tactics screen object when the load comes from its Tactics menu, else 0. */
static int load_team(uint32_t club, uint32_t team, int i, uint32_t screen)
{
    const SavedTeam *t = &teams.t[i];
    uint32_t staff[PICK_SLOTS] = {0};
    int want[PICK_SLOTS] = {0}, cannot[PICK_SLOTS] = {0};
    int32_t was[PICK_SLOTS];
    PickRow rows[50];
    rt_heap_zone = win_heap_zone_time;      /* the fixture search of picker_squad and picker_fill takes zone memory */
    busy++;
    int n = picker_squad(club, team, 0, rows, 50);
    for (int s = 0; s < ST_SLOTS && s < PICK_SLOTS; s++) {
        was[s] = t->staff[s];
        if (t->staff[s] < 0) continue;
        uint32_t st = squad_staff(club, t->staff[s]);
        int why = st ? 0 : -1;
        for (int k = 0; st && k < n; k++)
            if (rows[k].staff == st) why = rows[k].cannot;
        for (int q = 0; q < s; q++)
            if (st && staff[q] == st) why = -2;      /* twice in the file: keep the first */
        if (why) {
            want[s] = 1;
            cannot[s] = why;
            continue;
        }
        staff[s] = st;
    }
    picker_fill(club, team, staff, want);
    uint32_t store = rd32(g_mem, STORE), rec = record(club, team);
    int moved = 0;                          /* places whose player the load changes (the log, the teams check) */
    for (int s = 0; rec && s < PICK_SLOTS; s++)
        moved += (int32_t)rd32(g_mem, rec + 2 + 4 * (uint32_t)s) != (staff[s] ? (int32_t)rd32(g_mem, staff[s]) : -1);
    uint32_t drop[4] = {club, team, 0, 1}, empty[4] = {club, team, 0, 0};
    store_calls++;
    call_this(CLEAR, store, 4, drop);
    call_this(CLEAR, store, 4, empty);
    int stored = 0;
    for (int s = 0; s < PICK_SLOTS; s++) {
        if (!staff[s]) continue;
        uint32_t set[4] = {club, (uint32_t)s, staff[s], team};
        call_this(SET, store, 4, set);
        stored++;
    }
    int32_t now[ST_SLOTS];
    for (int s = 0; s < ST_SLOTS; s++) now[s] = s < PICK_SLOTS && staff[s] ? (int32_t)rd32(g_mem, staff[s]) : -1;
    int cap = st_captain_slot(t, now);
    if (cap >= 0) {
        uint32_t c[3] = {club, staff[cap], team};
        call_this(SET_CAPTAIN, store, 3, c);
        if (screen) wr32(g_mem, screen + SCREEN_CAPTAIN, (uint32_t)now[cap]);
    }
    store_calls--;
    busy--;
    line_count = 0;
    for (int s = 0; s < PICK_SLOTS && line_count < LINES; s++) {
        if (!want[s]) continue;
        char place[16], old[48], now[48];
        place_name(club, s, place, sizeof place);
        uint32_t gone = 0;
        for (uint32_t k = 0; k < 50 && !gone; k++) {    /* the name, also of a player who left (staff table) */
            uint32_t st = rd32(g_mem, club + SQUAD + 4 * k);
            if (st && rd32(g_mem, st) == (uint32_t)was[s]) gone = st;
        }
        if (!gone && was[s] >= 0 && (uint32_t)was[s] < rd32(g_mem, STAFF_COUNT))
            gone = rd32(g_mem, 0xae23bcu) + (uint32_t)was[s] * 0x6eu;
        staff_name(gone, old, sizeof old);
        staff_name(staff[s], now, sizeof now);
        if (!old[0]) snprintf(old, sizeof old, "A saved player");
        const char *why = cannot[s] == -2 ? say("is in the team twice", "tak\x90mda iki kez var") : reason_of(cannot[s] > 0 ? cannot[s] : 0);
        if (now[0]) snprintf(lines[line_count++], sizeof lines[0], say("%s: %s %s. %s plays.", "%s: %s %s. %s oynar."), place, old, why, now);
        else snprintf(lines[line_count++], sizeof lines[0],
                     say("%s: %s %s. Nobody can take the place.", "%s: %s %s. Bu yerde oynayacak kimse yok."), place, old, why);
    }
    if (t->captain >= 0 && cap < 0 && line_count < LINES) {
        char name[48];
        int32_t id = t->staff[t->captain];
        staff_name((uint32_t)id < rd32(g_mem, STAFF_COUNT) ? rd32(g_mem, 0xae23bcu) + (uint32_t)id * 0x6eu : 0, name,
                   sizeof name);
        snprintf(lines[line_count++], sizeof lines[0], "Captain: %s does not play. The captain does not change.",
                 name[0] ? name : "The saved captain");
    }
    fprintf(stderr, "recomp: saved teams: \"%s\" loaded, %d players, %d places changed, %d places moved, captain %s\n",
            t->name, stored, line_count, moved, cap >= 0 ? "set" : t->captain >= 0 ? "kept (he does not play)" : "none");
    for (int k = 0; k < line_count; k++) fprintf(stderr, "recomp: saved teams: %s\n", lines[k]);
    return line_count;
}

/* --- The box. --- */

static void box_text(int x1, int y1, int x2, int y2, uint32_t style, uint32_t colour, uint32_t flags, uint32_t font,
                     uint32_t text_colour, const char *s)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, style, colour, flags, font,
                      text_colour, text(s), 1};
    call_this(BOX_TEXT, SCREENS, 11, a);
}

static int area(int x1, int y1, int x2, int y2, int columns, uint32_t flags, uint32_t colour)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, (uint32_t)columns, 0, 1, 0, flags,
                      colour, 0xffffffffu};
    return (int16_t)call_this(AREA_CREATE, display(), 11, a);
}

static void button(int a, int column, const char *s, uint32_t id, uint32_t data)
{
    uint32_t b[11] = {(uint32_t)a, (uint32_t)column, 0, 0x30, rd16(g_mem, BUTTON_COLOUR), 0xc, 3,
                      rd16(g_mem, BUTTON_TEXT), text(s), id, data};
    call_this(CELL_BUTTON, SCREENS, 11, b);
}

/* The build, cdecl, no arguments: a frame as the password box (net_password.c). */
static void box_build(void)
{
    busy++;
    area(0, 0, 0x31f, 0x257, 1, 2, 0);
    uint32_t off[1] = {0};
    call(BACKGROUND_OFF, 1, off);
    uint32_t c[4] = {0, 0x38, 0, 0};
    uint32_t box_colour = call(COLOUR, 4, c) & 0xffff;
    uint32_t light = rd16(g_mem, TEXT_LIGHT);
    if (mode == 1) {
        int idx[ST_CLUB];
        int k = st_of_club(&teams, (int32_t)rd32(g_mem, box_club), (int32_t)box_team, idx, ST_CLUB);
        int bottom = 330 + 30 * (k ? k + 1 : 0);
        area(175, 120, 714, bottom + 50, 1, 0x30, box_colour);
        box_text(185, 130, 704, 170, 0x30, rd16(g_mem, TEXT_TITLE), 0xc, 4, rd16(g_mem, BUTTON_TEXT), "Save Team");
        box_text(195, 180, 694, 222, 1, 0, 0xc, 2, light,
                 k >= ST_CLUB || teams.n >= ST_MAX ? "No more teams fit. Delete one, or use a name below."
                                             : "Name for the eleven and substitutes. A name below is replaced.");
        uint32_t w[18] = {0x18, 195, 232, 694, 280, 0, 0, 0x22, rd16(g_mem, FIELD_COLOUR), 0, 0xc, 4,
                          rd16(g_mem, BUTTON_TEXT), field, NAME_MAX, FIELD_ID, 0, 0xffffffffu};
        call_this(WIDGET_CREATE, display(), 18, w);
        int b = area(185, 290, 704, 322, 2, 1, 0);
        button(b, 0, "Cancel", CANCEL_ID, 0);
        button(b, 1, "Save", SAVE_ID, 0);
        if (k) box_text(195, 330, 694, 356, 1, 0, 0xc, 2, light, "Saved teams of this club:");
        for (int j = 0; j < k; j++) {
            int y = 360 + 30 * j;
            box_text(205, y, 560, y + 26, 1, 0, 0xc, 3, rd16(g_mem, BUTTON_TEXT), teams.t[idx[j]].name);
            int d = area(570, y, 694, y + 26, 1, 1, 0);
            button(d, 0, "Delete", DELETE_ID, (uint32_t)idx[j]);
        }
    } else {
        int h = 30 * (line_count < 12 ? line_count : 12);
        area(125, 150, 764, 300 + h, 1, 0x30, box_colour);
        box_text(135, 160, 754, 200, 0x30, rd16(g_mem, TEXT_TITLE), 0xc, 4, rd16(g_mem, BUTTON_TEXT), "Team Loaded");
        box_text(145, 205, 744, 230, 1, 0, 0xc, 2, light, "The assistant changed these places:");
        for (int j = 0; j < line_count && j < 12; j++)
            box_text(145, 236 + 30 * j, 744, 262 + 30 * j, 1, 0, 0xc, 2, rd16(g_mem, BUTTON_TEXT), lines[j]);
        int b = area(345, 250 + h, 544, 282 + h, 1, 1, 0);
        button(b, 0, "Ok", OK_ID, 0);
    }
    busy--;
    rt_ret_cdecl(0);
}

/* The input, cdecl (s16 widget). */
static void box_input(void)
{
    int16_t w = (int16_t)rt_arg(0);
    uint32_t r = 0;
    if (w >= 0) {
        uint32_t at = display() + WIDGETS + (uint32_t)w * WIDGET_SIZE;
        uint32_t id = (uint16_t)rd32(g_mem, at + 8), data = rd32(g_mem, at + 0x48);
        if (id == CANCEL_ID || id == OK_ID) {
            r = CLOSE;
        } else if (id == SAVE_ID) {
            char name[ST_NAME];
            st_clean_name((const char *)g_mem + field, name);
            if (name[0] && save_current(box_club, box_team, name) >= 0) r = CLOSE;
        } else if (id == DELETE_ID && (int)data < teams.n) {
            fprintf(stderr, "recomp: saved teams: \"%s\" deleted\n", teams.t[data].name);
            st_remove(&teams, (int)data);
            r = REBUILD;
        }
    }
    rt_ret_cdecl(r);
}

static uint32_t box_build_fn(void) { return build_addr = rt_host_fn("saved_teams_build", box_build); }

static int box_open(int m, uint32_t club, uint32_t team)
{
    memory();
    mode = m;
    box_club = club;
    box_team = team;
    if (m == 1) {
        int idx[ST_CLUB];
        int k = st_of_club(&teams, (int32_t)rd32(g_mem, club), (int32_t)team, idx, ST_CLUB);
        memset(g_mem + field, 0, ST_NAME + 8);
        char name[ST_NAME];
        snprintf(name, sizeof name, k ? "Team %d" : "First XI", k + 1);
        win_put_str(field, name, ST_NAME);
    }
    uint32_t p[5] = {box_build_fn(), rt_host_fn("saved_teams_input", box_input), 1, 0, 0};
    rt_heap_zone = win_heap_zone_time;
    busy++;
    uint32_t pushed = call_this(PUSH, SCREENS, 5, p);
    busy--;
    if (!pushed) fprintf(stderr, "recomp: saved teams: box not opened\n");
    return pushed != 0;
}

/* Zone time of the heap (playersearch.c, win_heap_zone_time): a load, the push, build and input of the box and each
 * frame while it is on top. RECOMP_BOX_ZONE=0 turns it off, as for the Options box. */
int saved_teams_zone_time(void)
{
    static int off = -1;
    if (off < 0) {
        const char *v = getenv("RECOMP_BOX_ZONE");
        off = v && !strcmp(v, "0");
    }
    if (off || store_calls) return 0;
    if (busy) return 1;
    if (!build_addr) return 0;
    uint32_t node = rd32(g_mem, TOP_NODE);
    return node && rd32(g_mem, node) == build_addr;
}

/* --- The items of the two menus. --- */

static void popup_item(uint32_t popup, uint32_t t, uint32_t id, uint32_t data)
{
    uint32_t w[18] = {2, 0, 0, 0, 0, 0, 0, 0x10, rd16(g_mem, POPUP_COLOUR), rd16(g_mem, ITEM_HIGHLIGHT), 1, 1,
                      rd16(g_mem, ITEM_TEXT), t, 0, id, data, popup};
    call_this(WIDGET_CREATE, display(), 18, w);
}

/* The items in a popup (the Assistant drop-down, the Tactics menu): "Save team..." and one item per saved team of the
 * club and team. Data: ST_MAX for Save, else the index of the team. */
void saved_teams_items(uint32_t popup, uint32_t club, uint32_t team)
{
    if (!options_bool(OPT_SAVED_TEAMS) || !club) return;
    memory();
    win_put_str(item_text[ST_CLUB], "Save team...", ST_NAME + 16);
    popup_item(popup, item_text[ST_CLUB], TEAMS_ID, ST_MAX);
    int idx[ST_CLUB];
    int k = st_of_club(&teams, (int32_t)rd32(g_mem, club), (int32_t)team, idx, ST_CLUB);
    for (int j = 0; j < k; j++) {
        char t[ST_NAME + 16];
        snprintf(t, sizeof t, "Load %s", teams.t[idx[j]].name);
        win_put_str(item_text[j], t, ST_NAME + 16);
        popup_item(popup, item_text[j], TEAMS_ID, (uint32_t)idx[j]);
    }
}

/* An item of TEAMS_ID was clicked on a screen of club and team: the value that the screen's input returns. */
uint32_t saved_teams_clicked(uint32_t data, uint32_t club, uint32_t team, uint32_t screen)
{
    if (data == ST_MAX) return box_open(1, club, team) ? NEW_SCREEN : 0;
    if ((int)data >= teams.n || teams.t[data].club != (int32_t)rd32(g_mem, club) ||
        teams.t[data].team != (int32_t)team)
        return 0;
    if (!record(club, team)) return 0;                  /* no selection record: nothing to load into */
    if (!load_team(club, team, (int)data, screen)) return REBUILD;
    return box_open(2, club, team) ? NEW_SCREEN : REBUILD;
}
