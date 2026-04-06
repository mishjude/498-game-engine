#include "Input.h"

void Input::Init() {
    keyboard_states.clear();
}

void Input::ProcessEvent(const SDL_Event& e) {
    if (e.type == SDL_KEYDOWN) {
        SDL_Scancode sc = e.key.keysym.scancode;
        auto it = keyboard_states.find(sc);
        if (it == keyboard_states.end() || it->second == INPUT_STATE_UP || it->second == INPUT_STATE_JUST_BECAME_UP) {
            keyboard_states[sc] = INPUT_STATE_JUST_BECAME_DOWN;
        }
        // if already DOWN, leave as DOWN
    }
    else if (e.type == SDL_KEYUP) {
        SDL_Scancode sc = e.key.keysym.scancode;
        auto it = keyboard_states.find(sc);
        if (it == keyboard_states.end() || it->second == INPUT_STATE_DOWN || it->second == INPUT_STATE_JUST_BECAME_DOWN) {
            keyboard_states[sc] = INPUT_STATE_JUST_BECAME_UP;
        }
        // if already UP, leave as UP
    }
}

void Input::LateUpdate() {
    for (auto& pair : keyboard_states) {
        if (pair.second == INPUT_STATE_JUST_BECAME_DOWN) pair.second = INPUT_STATE_DOWN;
        if (pair.second == INPUT_STATE_JUST_BECAME_UP) pair.second = INPUT_STATE_UP;
    }
}

bool Input::GetKey(SDL_Scancode keycode) {
    auto it = keyboard_states.find(keycode);
    return it != keyboard_states.end() && (it->second == INPUT_STATE_DOWN || it->second == INPUT_STATE_JUST_BECAME_DOWN);
}

bool Input::GetKeyDown(SDL_Scancode keycode) {
    auto it = keyboard_states.find(keycode);
    return it != keyboard_states.end() && it->second == INPUT_STATE_JUST_BECAME_DOWN;
}

bool Input::GetKeyUp(SDL_Scancode keycode) {
    auto it = keyboard_states.find(keycode);
    return it != keyboard_states.end() && it->second == INPUT_STATE_JUST_BECAME_UP;
}