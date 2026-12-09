/* The save parts of Bosman Editor: the schema mark and the edited part (editor_parts.h has their layouts).
 *
 * season.c calls editor_parts_load at each load, before the original's load runs, and editor_parts_write with the other
 * parts of the runtime at each save. waits.c adds the mark to the text of an error box, display_report.c a line to the
 * report. None of this touches the game's memory: the state lives here, and the box text in runtime memory. */
#include "editor_parts.h"
#include "save_part.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef CM0102_VERSION
#define CM0102_VERSION "dev"
#endif

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

void editor_mark_bytes(uint8_t out[EDITOR_MARK_SIZE], const char *game_version)
{
    memset(out, 0, EDITOR_MARK_SIZE);
    put32(out, EDITOR_MARK_VERSION);
    put32(out + 4, EDITOR_MARK_SIZE);
    put32(out + EDITOR_MARK_SCHEMA_AT, EDITOR_SCHEMA_VERSION);
    snprintf((char *)out + EDITOR_MARK_GAME_AT, EDITOR_MARK_GAME_SIZE, "%s", game_version);
}

void editor_edited_parse(const uint8_t *data, uint32_t size, EditorEdited *out)
{
    memset(out, 0, sizeof *out);
    out->edited = 1;
    snprintf(out->app, sizeof out->app, "unknown");
    if (!data || size < EDITOR_EDITED_SIZE) { out->damaged = 1; return; }
    uint32_t version = get32(data), length = get32(data + 4);
    if (version < 1 || length < EDITOR_EDITED_SIZE || length > size) { out->damaged = 1; return; }
    const uint8_t *t = data + EDITOR_EDITED_APP_AT;
    size_t n = 0;
    while (n < EDITOR_EDITED_APP_SIZE - 1 && t[n]) {
        out->app[n] = t[n] < 0x20 || t[n] == 0x7f ? '?' : (char)t[n];
        n++;
    }
    out->app[n] = 0;
    if (!n) snprintf(out->app, sizeof out->app, "unknown");
    out->count = get32(data + EDITOR_EDITED_COUNT_AT);
    out->schema = get32(data + EDITOR_EDITED_SCHEMA_AT);
}

void editor_box_text(const char *text, const EditorEdited *e, char *out, size_t room)
{
    char mark[80];
    int m = snprintf(mark, sizeof mark, " - edited save (Bosman Editor %s)", e->app);
    if (m < 0 || (size_t)m >= room) { snprintf(out, room, "%s", text); return; }
    /* The original text is cut first, so the mark is always whole. */
    snprintf(out, room, "%.*s%s", (int)(room - 1 - (size_t)m), text, mark);
}

void editor_report_line(const EditorEdited *e, char *out, size_t room)
{
    if (e->damaged) snprintf(out, room, "Edited save: changed by Bosman Editor (its edited part is damaged)\n");
    else snprintf(out, room, "Edited save: changed by Bosman Editor %s, %u time%s\n", e->app, e->count,
                  e->count == 1 ? "" : "s");
}

/* The game side. */

static EditorEdited now;
static uint8_t *raw;               /* the bytes of the edited part as the save held them, NULL when damaged */
static uint32_t raw_size;

void editor_parts_reset(void)
{
    free(raw);
    raw = NULL;
    raw_size = 0;
    memset(&now, 0, sizeof now);
}

void editor_parts_load(const char *host)
{
    editor_parts_reset();
    if (!host) return;
    uint8_t *data = NULL;
    uint32_t size = 0;
    int r = save_part_read(host, EDITOR_EDITED_PART, 0, EDITOR_EDITED_MAX, &data, &size);
    if (r == 0) return;
    editor_edited_parse(r == 1 ? data : NULL, r == 1 ? size : 0, &now);
    if (r == 1) {
        raw = data;
        raw_size = size;
    } else {
        free(data);
    }
    fprintf(stderr, "recomp: the save is edited (Bosman Editor %s%s)\n", now.app,
            now.damaged ? ", its edited part is damaged" : "");
}

const EditorEdited *editor_parts_edited(void) { return &now; }

int editor_parts_write(const char *host)
{
    uint8_t mark[EDITOR_MARK_SIZE];
    editor_mark_bytes(mark, CM0102_VERSION);
    int bad = save_part_add(host, EDITOR_MARK_PART, mark, sizeof mark) ? 1 : 0;
    if (!now.edited) return bad;
    if (raw) return save_part_add(host, EDITOR_EDITED_PART, raw, raw_size) ? 2 : bad;
    /* A part that could not be read: the save keeps a part of version 1 with app "unknown", count 1 and schema 0. */
    uint8_t fresh[EDITOR_EDITED_SIZE];
    memset(fresh, 0, sizeof fresh);
    put32(fresh, EDITOR_EDITED_VERSION);
    put32(fresh + 4, EDITOR_EDITED_SIZE);
    snprintf((char *)fresh + EDITOR_EDITED_APP_AT, EDITOR_EDITED_APP_SIZE, "unknown");
    put32(fresh + EDITOR_EDITED_COUNT_AT, 1);
    return save_part_add(host, EDITOR_EDITED_PART, fresh, sizeof fresh) ? 2 : bad;
}
