#ifndef INPUT_H
#define INPUT_H

#include "SDL2/SDL.h"
#include <unordered_map>
#include <vector>
#include <string>

enum INPUT_STATE { INPUT_STATE_UP, INPUT_STATE_JUST_BECAME_DOWN, INPUT_STATE_DOWN, INPUT_STATE_JUST_BECAME_UP };

class Input
{
public:
    static void Init(); // Call before main loop begins.
    static void ProcessEvent(const SDL_Event& e); // Call every frame at start of event loop.
    static void LateUpdate(); // Call after frame update, at end of loop

    static bool GetKey(SDL_Scancode keycode);
    static bool GetKeyDown(SDL_Scancode keycode);
    static bool GetKeyUp(SDL_Scancode keycode);

    static bool IsKeyDownString(const std::string& key);
    static bool IsKeyPressedString(const std::string& key);
    static bool IsKeyReleasedString(const std::string& key);

private:
    static inline std::unordered_map<SDL_Scancode, INPUT_STATE> keyboard_states;
};

#endif