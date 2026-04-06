#include "Input.h"

std::unordered_map<SDL_Scancode, bool> Input::key_states;

void Input::HandleEvent(const SDL_Event& e)
{
    if (e.type == SDL_KEYDOWN) {
        key_states[e.key.keysym.scancode] = true;
    }
    else if (e.type == SDL_KEYUP) {
        key_states[e.key.keysym.scancode] = false;
    }
}

bool Input::GetKey(SDL_Scancode key)
{
    return key_states[key];
}