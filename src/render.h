#ifndef RENDER_H
#define RENDER_H

#include "app.h"
#include <SDL.h>

enum { VIEW_W = 640, VIEW_H = 680 };

void render(SDL_Renderer *r, const App *a);

#endif
