/* The frame into the window's back buffer, without the present (user32.c draw_frame): the picture, the
 * overlay drawn on it (the name underline) and the bars around it. No game memory here, so that a test can
 * read the pixels (tests/winscale/test_frame.c). */
#ifndef FRAME_H
#define FRAME_H

#include <SDL.h>

/* The clear paints the bars with the draw colour of the renderer, which the overlay changes. So each clear
 * sets black first (issues 256 and 270: the bars took the colour of the name underline). */
static inline void frame_clear(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

/* work: the texture of work_k times the picture size for sharp scaling, or NULL (update_scaling). */
static inline void frame_draw(SDL_Renderer *renderer, SDL_Texture *texture, SDL_Texture *work, int work_k,
                              void (*overlay)(SDL_Renderer *))
{
    if (work && !SDL_SetRenderTarget(renderer, work)) {
        /* The target has the size of the work texture and scale 1; SDL gives back the window's view after. */
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        SDL_RenderSetScale(renderer, (float)work_k, (float)work_k);
        overlay(renderer);
        SDL_SetRenderTarget(renderer, NULL);
        frame_clear(renderer);
        SDL_RenderCopy(renderer, work, NULL, NULL);
    } else {
        if (work) SDL_SetTextureScaleMode(texture, SDL_ScaleModeLinear);   /* the target failed: no uneven letters */
        frame_clear(renderer);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        overlay(renderer);
    }
}

#endif
