#include "app.h"
#include "audio.h"
#include "render.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MIN_FRAME_MS = 8, MAX_FRAME_MS = 100 };

static int translate(SDL_Keycode k)
{
    if (k >= SDLK_a && k <= SDLK_z)
        return 'A' + (int)(k - SDLK_a);
    switch (k) {
    case SDLK_LEFT:      return KEY_LEFT;
    case SDLK_RIGHT:     return KEY_RIGHT;
    case SDLK_UP:        return KEY_UP;
    case SDLK_DOWN:      return KEY_DOWN;
    case SDLK_SPACE:     return KEY_SPACE;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:  return KEY_ENTER;
    case SDLK_ESCAPE:    return KEY_ESC;
    case SDLK_BACKSPACE: return KEY_BACKSPACE;
    default:             return 0;
    }
}

int main(int argc, char **argv)
{
    (void)argc, (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "block-game: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Block Game", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, VIEW_W, VIEW_H, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (!renderer) {
        fprintf(stderr, "block-game: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_RenderSetLogicalSize(renderer, VIEW_W, VIEW_H);

    /* Sized to fit: a cut-off path could name some other file and overwrite it. */
    char *dir = SDL_GetBasePath();
    const char *base = dir ? dir : "";
    size_t size = strlen(base) + sizeof "scores.txt";
    char *scores_path = malloc(size);
    if (!scores_path) {
        fprintf(stderr, "block-game: out of memory\n");
        SDL_Quit();
        return 1;
    }
    snprintf(scores_path, size, "%sscores.txt", base);
    SDL_free(dir);

    static App app;
    app_init(&app, scores_path, (uint32_t)time(NULL) ^ (uint32_t)SDL_GetPerformanceCounter());
    audio_open();

    Uint32 last = SDL_GetTicks();
    while (!app.quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                app.quit = true;
            else if ((e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) && !e.key.repeat) {
                int key = translate(e.key.keysym.sym);
                if (key)
                    app_key(&app, key, e.type == SDL_KEYDOWN);
            }
        }

        Uint32 now = SDL_GetTicks();
        app_update(&app, (int)SDL_min(now - last, MAX_FRAME_MS));
        last = now;

        audio_music(app_music(&app), app.music_volume);
        if (app.sfx_on)
            audio_events(app.game.events);
        app.game.events = 0;

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        render(renderer, &app);
        SDL_RenderPresent(renderer);

        /* vsync normally paces the loop; this covers systems without it */
        Uint32 spent = SDL_GetTicks() - now;
        if (spent < MIN_FRAME_MS)
            SDL_Delay(MIN_FRAME_MS - spent);
    }

    audio_close();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    free(scores_path);
    return 0;
}
