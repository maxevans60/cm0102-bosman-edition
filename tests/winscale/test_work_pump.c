/* The events of the window while the game works (work_pump.h, 0.8.0 slice 22). */
#define SDL_MAIN_HANDLED
#include "work_pump.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); fails++; } } while (0)

static SDL_Event ev(uint32_t type, int x)
{
    SDL_Event e;
    memset(&e, 0, sizeof e);
    e.type = type;
    if (type == SDL_MOUSEMOTION) e.motion.x = x;
    else if (type == SDL_MOUSEBUTTONDOWN || type == SDL_MOUSEBUTTONUP) e.button.x = x;
    return e;
}

static WorkList l;

static int add(uint32_t type, int x)
{
    SDL_Event e = ev(type, x);
    return work_list_add(&l, &e);
}

int main(void)
{
    /* Only the window itself is handled during work. */
    uint32_t input[] = {SDL_QUIT, SDL_DROPFILE, SDL_MOUSEMOTION, SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP, SDL_MOUSEWHEEL,
                        SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT};
    for (size_t i = 0; i < sizeof input / sizeof *input; i++) {
        SDL_Event e = ev(input[i], 0);
        CHECK(work_event_class(&e) == 2);
    }
    uint32_t now[] = {SDL_WINDOWEVENT, SDL_RENDER_TARGETS_RESET, SDL_RENDER_DEVICE_RESET};
    for (size_t i = 0; i < 3; i++) {
        SDL_Event e = ev(now[i], 0);
        CHECK(work_event_class(&e) == 1);
    }
    SDL_Event r = ev(SDL_KEYDOWN, 0);
    r.key.repeat = 1;
    CHECK(work_event_class(&r) == 0);

    /* Moves in a row: the last one, and the order round a click stays. */
    for (int i = 0; i < 100000; i++) CHECK(add(SDL_MOUSEMOTION, i));
    CHECK(l.n == 1 && l.e[0].motion.x == 99999);
    add(SDL_MOUSEBUTTONDOWN, 5);
    add(SDL_MOUSEBUTTONUP, 6);
    add(SDL_MOUSEMOTION, 7);
    add(SDL_MOUSEMOTION, 8);
    CHECK(l.n == 4 && l.e[1].type == SDL_MOUSEBUTTONDOWN && l.e[2].button.x == 6 && l.e[3].motion.x == 8);

    /* Full: presses are lost, ups and the quit are not. */
    while (l.n < WORK_KEEP) CHECK(add(SDL_MOUSEBUTTONDOWN, 0));
    CHECK(!add(SDL_MOUSEBUTTONDOWN, 0) && !add(SDL_TEXTINPUT, 0) && !add(SDL_DROPFILE, 0));
    CHECK(add(SDL_MOUSEBUTTONUP, 0) && add(SDL_QUIT, 0));
    while (l.n < WORK_KEEP_ALL) CHECK(add(SDL_KEYUP, 0));
    CHECK(!add(SDL_KEYUP, 0) && l.n == WORK_KEEP_ALL);
    if (!fails) printf("work pump: all checks pass\n");
    return fails != 0;
}
