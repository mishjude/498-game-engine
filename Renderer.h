#ifndef RENDERER_H
#define RENDERER_H

#include "SDL2/SDL.h"
#include <iostream>
#include "EngineUtils.h"
#include "Helper.h"

class Renderer {
public:
    SDL_Window* window;
    SDL_Renderer* renderer;
    Uint8 clear_r, clear_g, clear_b;

    Renderer();
    ~Renderer();

    bool Init(const EngineUtils& utils);
    void Clear();
    void Present();
    void Destroy();
};

#endif // RENDERER_H