#pragma once

#include <string>
#include "SDL_mixer/SDL_mixer.h"

class AudioDB {
public:
    static bool Init();
    static void LoadAndPlayBGM(const std::string& name);
    static void LoadAndPlayClip(const std::string& name);
    static void StopBGM();
    static void Shutdown();

private:
    static inline bool bgm_loaded = false;
    static inline bool clip_loaded = false;
};