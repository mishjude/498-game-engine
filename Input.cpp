#include "Input.h"

// Static members
const Uint8* Input::current_state = nullptr;
std::unordered_map<SDL_Scancode, bool> Input::previous_state;

void Input::Update() {
    // Get current keyboard state
    current_state = SDL_GetKeyboardState(NULL);

    // Update previous state map
    for (int i = 0; i < SDL_NUM_SCANCODES; i++) {
        previous_state[(SDL_Scancode)i] = current_state[i];
    }
}

bool Input::GetKey(SDL_Scancode key) {
    if (!current_state) return false;
    return current_state[key];
}

bool Input::GetKeyDown(SDL_Scancode key) {
    if (!current_state) return false;

    bool current = current_state[key];
    bool previous = previous_state[key];

    return current && !previous;
}

bool Input::GetKeyUp(SDL_Scancode key) {
    if (!current_state) return false;

    bool current = current_state[key];
    bool previous = previous_state[key];

    return !current && previous;
}