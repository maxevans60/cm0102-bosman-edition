/* The window while the game works (user32.c win_work_pump, 0.8.0 slice 22, issue 84): which SDL events are handled
 * at once, and the list that keeps the others for the next input poll (win_poll_events). No game memory here. */
#ifndef WORK_PUMP_H
#define WORK_PUMP_H

#include <SDL.h>

#define WORK_PUMP_MS 50u           /* the time between two pumps, at the least */
#define WORK_KEEP 512              /* events of the list that the player can repeat without end */
#define WORK_KEEP_ALL 1024         /* with those that must not be lost */

/* 1: at once (the window itself). 2: kept for the next input poll (input, quit, a link). 0: no code reads it. */
static inline int work_event_class(const SDL_Event *e)
{
    switch (e->type) {
    case SDL_WINDOWEVENT: case SDL_RENDER_TARGETS_RESET: case SDL_RENDER_DEVICE_RESET:
        return 1;
    case SDL_KEYDOWN:
        return e->key.repeat ? 0 : 2;          /* the repeats of a key that is down: the game does not see the hold */
    case SDL_QUIT: case SDL_DROPFILE: case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEWHEEL: case SDL_KEYUP: case SDL_TEXTINPUT:
        return 2;
    default:
        return 0;
    }
}

typedef struct {
    SDL_Event e[WORK_KEEP_ALL];
    int n;
    int repeat;                    /* the last key event was a repeat that was left out: its text goes too */
} WorkList;

/* Adds e in order. A pointer move directly after a pointer move takes its place, so a long day with a moving
 * pointer cannot fill the message queue and push a click out. When the list is full, presses and text are lost, and
 * the ups and a quit are kept: 1 when e is in the list. */
static inline int work_list_add(WorkList *l, const SDL_Event *e)
{
    if (e->type == SDL_MOUSEMOTION && l->n && l->e[l->n - 1].type == SDL_MOUSEMOTION) {
        l->e[l->n - 1] = *e;
        return 1;
    }
    int must = e->type == SDL_QUIT || e->type == SDL_MOUSEBUTTONUP || e->type == SDL_KEYUP;
    if (l->n >= (must ? WORK_KEEP_ALL : WORK_KEEP)) return 0;
    l->e[l->n++] = *e;
    return 1;
}

/* One event during work: 1 when the window code must handle it now. A link that is not kept is freed. */
static inline int work_take(WorkList *l, SDL_Event *e)
{
    int c = work_event_class(e);
    if (e->type == SDL_TEXTINPUT && l->repeat) { l->repeat = 0; return 0; }
    if (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) l->repeat = e->type == SDL_KEYDOWN && e->key.repeat;
    if (c == 2 && !work_list_add(l, e) && e->type == SDL_DROPFILE) SDL_free(e->drop.file);
    return c == 1;
}

/* The next input poll: first the write that waited, then the kept events in their order. */
static inline void work_give(WorkList *l, int *sync_later, void (*sync)(void), void (*handle)(SDL_Event *))
{
    if (*sync_later) {
        *sync_later = 0;
        sync();
    }
    for (int i = 0; i < l->n; i++) handle(&l->e[i]);
    l->n = 0;
    l->repeat = 0;
}

/* The Screen Mode row after a resize: 1 when it may be written now, 0 when it waits for work_give. */
static inline int work_sync_now(int in_work, int *sync_later)
{
    if (in_work) *sync_later = 1;
    return !in_work;
}

/* 1 when the event watch paints: the system holds the thread in SDL_PollEvent, no paint runs, the window is not full
 * screen (there the poll paints after the change of mode), and the last paint is 16 ms or more ago. */
static inline int work_watch_paints(const SDL_Event *e, int in_poll, int painting, int own_thread, int full,
                                    uint64_t since)
{
    return e->type == SDL_WINDOWEVENT && in_poll && own_thread && !painting && !full && since >= 16 &&
           (e->window.event == SDL_WINDOWEVENT_EXPOSED || e->window.event == SDL_WINDOWEVENT_SIZE_CHANGED);
}

#endif
