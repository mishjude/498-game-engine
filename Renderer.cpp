#include "Renderer.h"

// Constructor initializes members
Renderer::Renderer()
    : window(nullptr), renderer(nullptr), clear_r(255), clear_g(255), clear_b(255) {
}

// Destructor ensures cleanup
Renderer::~Renderer() {
    Destroy();
}

bool Renderer::Init(const EngineUtils& utils) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }

    window = Helper::SDL_CreateWindow(
        utils.actual_game_title.c_str(),
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        utils.actual_cam_width,
        utils.actual_cam_height,
        SDL_WINDOW_SHOWN
    );

    renderer = Helper::SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    clear_r = utils.clear_r;
    clear_g = utils.clear_g;
    clear_b = utils.clear_b;

    return window && renderer;
}

void Renderer::Clear() {
    SDL_SetRenderDrawColor(renderer, clear_r, clear_g, clear_b, 255);
    SDL_RenderClear(renderer);
}

void Renderer::Present() {
    Helper::SDL_RenderPresent(renderer);
}

void Renderer::Destroy() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
}