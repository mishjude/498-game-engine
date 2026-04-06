#pragma once
#include "SDL2/SDL.h"
#include <unordered_map>

class Input {
public:
    static void HandleEvent(const SDL_Event& e);
    static bool GetKey(SDL_Scancode key);

private:
    static std::unordered_map<SDL_Scancode, bool> key_states;
};