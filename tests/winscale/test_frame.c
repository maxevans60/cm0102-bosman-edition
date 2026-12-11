/* The bars beside the picture stay black after the overlay set a draw colour (issues 256 and 270, frame.h).
 * A software renderer on a 16:9 surface with the widescreen picture of 1280x800, so no window and no game.
 * The screen dumps of the game leave the bars out, so this reads the renderer's own pixels. */
#include "frame.h"

#include <stdio.h>

#define OUT_W 1600
#define OUT_H 900
#define PIC_W 1280
#define PIC_H 800
#define BAR 80              /* (1600 - 900 * 1280 / 800) / 2 */

static int overlay_on;

/* As names_draw: a white line on the picture, drawn only while the mouse is on a name. */
static void overlay(SDL_Renderer *r)
{
    if (!overlay_on) return;
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_Rect line = {100, 100, 200, 1};
    SDL_RenderFillRect(r, &line);
}

static uint32_t pixel(SDL_Surface *s, int x, int y)
{
    return ((const uint32_t *)((const uint8_t *)s->pixels + y * s->pitch))[x] & 0xffffffu;
}

static int check(const char *name, int ok)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    return !ok;
}

static int run(int work_k, const char *way)
{
    SDL_Surface *out = SDL_CreateRGBSurfaceWithFormat(0, OUT_W, OUT_H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *r = out ? SDL_CreateSoftwareRenderer(out) : NULL;
    SDL_Texture *texture = r ? SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STATIC, PIC_W, PIC_H) : NULL;
    SDL_Texture *work = NULL;
    if (texture && work_k > 1)
        work = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, PIC_W * work_k, PIC_H * work_k);
    static uint16_t picture[PIC_W * PIC_H];
    for (int i = 0; i < PIC_W * PIC_H; i++) picture[i] = 0x001f;           /* blue */
    if (!texture || (work_k > 1 && !work) || SDL_UpdateTexture(texture, NULL, picture, PIC_W * 2)
        || SDL_RenderSetLogicalSize(r, PIC_W, PIC_H)) {
        printf("FAIL %s: setup: %s\n", way, SDL_GetError());
        return 1;
    }
    int failed = 0;
    char name[100];
    /* Three frames: no line yet, the mouse on a name, the mouse off it again. */
    static const struct { int on; const char *what; } frames[] = {
        {0, "first frame"}, {1, "with the line"}, {0, "after the line"}, {0, "one frame later"}};
    for (size_t f = 0; f < sizeof frames / sizeof frames[0]; f++) {
        overlay_on = frames[f].on;
        frame_draw(r, texture, work, work_k, overlay);
        SDL_RenderFlush(r);
        int black = 1;
        for (int y = 0; y < OUT_H; y += 31)
            black &= !pixel(out, 0, y) && !pixel(out, BAR - 2, y) && !pixel(out, OUT_W - BAR + 1, y)
                     && !pixel(out, OUT_W - 1, y);
        snprintf(name, sizeof name, "%s, %s: black bars", way, frames[f].what);
        failed += check(name, black);
        snprintf(name, sizeof name, "%s, %s: the picture is drawn", way, frames[f].what);
        failed += check(name, pixel(out, OUT_W / 2, OUT_H / 2) == 0x0000ffu);
        SDL_RenderPresent(r);
    }
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(out);
    return failed;
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    int failed = run(1, "direct");
    failed += run(2, "work texture");
    return failed ? 1 : 0;
}
