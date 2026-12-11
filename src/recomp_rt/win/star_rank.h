/* The three star players of a squad, without game memory, so that tests/colours can test it
 * (star_players.c, 0.8.0 slice 15, issue 123). Input: a rating for each player (the best XI rating,
 * pick_score.h) and PICK_UNSCORED for a player with no visible key attribute. */
#ifndef RECOMP_STAR_RANK_H
#define RECOMP_STAR_RANK_H

#include <stdint.h>

#define STAR_COUNT 3

/* Puts the ids of the best STAR_COUNT players into out (0 for an empty place) and returns how many. A
 * player appears once, with his best rating, even when ids repeats him. A player with no rating (a negative
 * rating) is never a star. A tie goes to the lower id, so the answer does not depend on the input order. */
static inline int star_rank(const uint32_t *ids, const int *rating, int n, uint32_t out[STAR_COUNT])
{
    int count = 0, best[STAR_COUNT] = {0};
    for (int i = 0; i < STAR_COUNT; i++) out[i] = 0;
    for (int i = 0; i < n; i++) {
        if (!ids[i] || rating[i] < 0) continue;
        int dup = -1;
        for (int j = 0; j < count; j++)
            if (out[j] == ids[i]) dup = j;
        if (dup >= 0) {
            if (rating[i] <= best[dup]) continue;
            for (int j = dup; j + 1 < count; j++) { out[j] = out[j + 1]; best[j] = best[j + 1]; }
            count--;                      /* remove it, then insert at its new place below */
        }
        int at = count;
        while (at > 0 && (rating[i] > best[at - 1] || (rating[i] == best[at - 1] && ids[i] < out[at - 1]))) at--;
        if (at >= STAR_COUNT) continue;
        int last = count < STAR_COUNT ? count : STAR_COUNT - 1;
        for (int j = last; j > at; j--) { out[j] = out[j - 1]; best[j] = best[j - 1]; }
        out[at] = ids[i];
        best[at] = rating[i];
        if (count < STAR_COUNT) count++;
    }
    return count;
}

/* The marks of the names that get a star or a "*". A mark is the display, the widget number and the staff record of a
 * name, with how the name was built: ink is the colour of its "*" (star_style = asterisk), or STAR_MARK_YELLOW. The game's display reset (0x55f7c0) forgets the marks of that display, so a mark never outlives the
 * build of its screen. Two names in one row (the squad list puts two halves side by side, 0x45c013) are two
 * marks: adding a mark never removes another. */
#define STAR_MARKS 64
#define STAR_MARK_YELLOW (-1)
typedef struct { uint32_t display; int widget; uint32_t person; int ink; } StarMark;
typedef struct { StarMark m[STAR_MARKS]; int n; } StarMarks;

static inline void star_marks_forget(StarMarks *s, uint32_t display)
{
    int keep = 0;
    for (int i = 0; i < s->n; i++)
        if (s->m[i].display != display) s->m[keep++] = s->m[i];
    s->n = keep;
}

/* 1 when the mark is kept, 0 when the list is full. */
static inline int star_marks_add(StarMarks *s, uint32_t display, int widget, uint32_t person, int ink)
{
    if (s->n >= STAR_MARKS) return 0;
    s->m[s->n].display = display, s->m[s->n].widget = widget, s->m[s->n].person = person,
    s->m[s->n++].ink = ink;
    return 1;
}

/* The mark when widget of display holds a marked name of this person, else 0. */
static inline const StarMark *star_marks_find(const StarMarks *s, uint32_t display, int widget, uint32_t person)
{
    for (int i = 0; i < s->n; i++)
        if (s->m[i].display == display && s->m[i].widget == widget && s->m[i].person == person) return &s->m[i];
    return 0;
}

#endif
