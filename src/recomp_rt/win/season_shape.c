/* The shape interface of the format-row check (0.7.4 slice 1): the notes and the game's key. See season_shape.h. */
#include "win.h"
#include "season_shape.h"
#include "season_rules.h"
#include "season_sizes_arg.h"
#include "season_split.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOTES_MAX 4096
#define WORD_MAX 24
#define PIECE_MAX 840              /* "form:" and a text: slice 19b, and the form of a club cup chain (27b) */
#define PIECES_MAX 16

typedef struct {
    uint32_t comp;
    int season;
    char word[WORD_MAX];        /* the word of the piece, without ":N" */
    char piece[PIECE_MAX];      /* the piece as the key writes it */
    int structure;              /* 1: replaces the structure word */
} ShapeNote;

static ShapeNote notes[NOTES_MAX];
static int note_count;
static int shape_on;
static int lost;                /* notes not kept and keys cut short: the report fails the check on any */

int season_shape_lost(void) { return lost; }

int season_shape_on(void) { return shape_on; }
void season_shape_set_on(int on) { shape_on = on; }

static void note_text(uint32_t comp, int season, const char *word, const char *piece, int structure);

static void note(uint32_t comp, int season, const char *word, int n, int structure)
{
    char piece[WORD_MAX];
    if (!word || !*word) return;
    if (n >= 0) snprintf(piece, sizeof piece, "%s:%d", word, n);
    else snprintf(piece, sizeof piece, "%s", word);
    note_text(comp, season, word, piece, structure);
}

static void note_text(uint32_t comp, int season, const char *word, const char *piece, int structure)
{
    if (!shape_on || !comp) return;
    char base[WORD_MAX];
    snprintf(base, sizeof base, "%s", structure ? "structure" : word);
    /* A second note of the same word for the same object and season replaces the first (a set-up that runs twice). */
    for (int i = 0; i < note_count; i++) {
        ShapeNote *s = &notes[i];
        if (s->comp == comp && s->season == season && !strcmp(s->word, base)) {
            snprintf(s->piece, sizeof s->piece, "%s", piece);
            return;
        }
    }
    if (note_count >= NOTES_MAX) {
        if (!lost) fprintf(stderr, "recomp: format: more than %d shape notes, the rest are not kept\n", NOTES_MAX);
        lost++;
        return;
    }
    ShapeNote *s = &notes[note_count++];
    s->comp = comp;
    s->season = season;
    s->structure = structure;
    snprintf(s->word, sizeof s->word, "%s", base);
    snprintf(s->piece, sizeof s->piece, "%s", piece);
}

void season_shape_form(uint32_t comp, int season, const char *form)
{
    if (form && strlen(form) + sizeof "form:" > PIECE_MAX) {
        fprintf(stderr, "recomp: format: a form of %zu characters is not kept: season %d, %.60s\n", strlen(form), season, form);
        lost++;
        return;
    }
    note(comp, season, "form", -1, 0);
    for (int i = 0; i < note_count; i++)
        if (notes[i].comp == comp && notes[i].season == season && !strcmp(notes[i].word, "form"))
            snprintf(notes[i].piece, sizeof notes[i].piece, "%s%s", form ? "form:" : "", form ? form : "");
}

void season_shape_structure(uint32_t comp, int season, const char *word) { note(comp, season, word, -1, 1); }
void season_shape_ladder(uint32_t comp, int season, int clubs) { note(comp, season, "ladder", clubs, 0); }
void season_shape_playout(uint32_t comp, int season, int clubs) { note(comp, season, "playout", clubs, 0); }
void season_shape_europe(uint32_t comp, int season, int clubs) { note(comp, season, "europe", clubs, 0); }
void season_shape_group(uint32_t comp, int season, int clubs) { note(comp, season, "group", clubs, 0); }
void season_shape_final(uint32_t comp, int season, int clubs) { note(comp, season, "final", clubs, 0); }
void season_shape_title(uint32_t comp, int season, int clubs) { note(comp, season, "title", clubs, 0); }
void season_shape_tiebreak(uint32_t comp, int season) { note(comp, season, "tiebreak", -1, 0); }
void season_shape_transition(uint32_t comp, int season) { note(comp, season, "transition", -1, 0); }

void season_shape_cup(uint32_t comp, int season, int rounds, int groups)
{
    note(comp, season, "rounds", rounds, 0);
    if (groups > 0) note(comp, season, "cupgroups", groups, 0);
}

void season_shape_fail(void) { lost += shape_on; }

const char *season_shape_form_of(uint32_t comp, int season)
{
    for (int i = 0; i < note_count; i++)
        if (notes[i].comp == comp && notes[i].season == season && !strcmp(notes[i].word, "form"))
            return strncmp(notes[i].piece, "form:", 5) ? "" : notes[i].piece + 5;   /* "" when the form was dropped */
    return "";
}

static int cmp_piece(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }

static const ShapeNote *find(uint32_t comp, int season, const char *word)
{
    for (int i = 0; i < note_count; i++)
        if (notes[i].comp == comp && notes[i].season == season && !strcmp(notes[i].word, word)) return &notes[i];
    return NULL;
}

void season_shape_key(uint32_t comp, const char *file, int kind, int season, char *out, size_t n)
{
    char structure[WORD_MAX], places[2][WORD_MAX] = {"", ""};
    const ShapeNote *s = find(comp, season, "structure");
    if (kind == SEASON_KIND_LEAGUE) {
        snprintf(structure, sizeof structure, "table");
        int clubs = (int16_t)rd16(g_mem, comp + 0x3e);
        SeasonSplit sp;
        if (file && !strcmp(file, "sco_prm"))
            snprintf(structure, sizeof structure, "split:6+6");   /* the original's own split (season_split.h, D7) */
        else if (file && season_split_of(comp, file, clubs, season_split_meetings(comp), &sp)) {
            int at = snprintf(structure, sizeof structure, "split:");
            for (int k = 0; k < sp.parts && at < (int)sizeof structure; k++)
                at += snprintf(structure + at, sizeof structure - (size_t)at, "%s%d", k ? "+" : "", sp.size[k]);
        }
        int up = (int8_t)g_mem[comp + 0xbe], po_up = (int8_t)g_mem[comp + 0xbf], po_down = (int8_t)g_mem[comp + 0xc0];
        int down = (int8_t)g_mem[comp + 0xc1];
        season_arg_report_places(comp, &up, &po_up, &po_down, &down);
        if (po_up > 0) snprintf(places[0], WORD_MAX, "ladder:%d", po_up);
        if (po_down > 0) snprintf(places[1], WORD_MAX, "playout:%d", po_down);
    } else
        snprintf(structure, sizeof structure, "%s", kind == SEASON_KIND_CUP ? "cup" : "comp");
    if (s) snprintf(structure, sizeof structure, "%.23s", s->piece);
    const char *pieces[PIECES_MAX];
    int np = 0;
    /* A group note (slice 4): the promotion play-off places play a group, so they give no ladder piece. */
    if (*places[0] && !find(comp, season, "ladder") && !find(comp, season, "group")) pieces[np++] = places[0];
    if (*places[1] && !find(comp, season, "playout")) pieces[np++] = places[1];
    for (int i = 0; i < note_count; i++)
        if (notes[i].comp == comp && notes[i].season == season && !notes[i].structure && *notes[i].piece) {
            if (np < PIECES_MAX) pieces[np++] = notes[i].piece;
            else lost++;
        }
    qsort(pieces, (size_t)np, sizeof pieces[0], cmp_piece);
    int at = snprintf(out, n, "%s", structure);
    for (int i = 0; i < np && at >= 0 && (size_t)at < n; i++) at += snprintf(out + at, n - (size_t)at, " %s", pieces[i]);
    if (at < 0 || (size_t)at >= n) lost++;
}
