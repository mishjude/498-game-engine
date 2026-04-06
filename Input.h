#pragma once

#include <SDL.h>
#include <unordered_map>

class Input {
public:
    // Call once per frame (VERY IMPORTANT)
    static void Update();

    // Key states
    static bool GetKey(SDL_Scancode key);       // held
    static bool GetKeyDown(SDL_Scancode key);   // pressed this frame
    static bool GetKeyUp(SDL_Scancode key);     // released this frame

private:
    static const Uint8* current_state;
    static std::unordered_map<SDL_Scancode, bool> previous_state;
};