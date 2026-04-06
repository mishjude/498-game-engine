#pragma once

#include <string>
#include "SDL_mixer/SDL_mixer.h"
#include <unordered_map>

class AudioDB {
public:
    static bool Init();
    static void LoadAndPlayBGM(const std::string& name);
    static void LoadAndPlayClip(const std::string& name);
    static void LoadAndPlaySFX(const std::string& name, int channel);
    static Mix_Chunk* LoadAudioClip(const std::string& name);
    static void StopBGM();
    static void Shutdown();
    static std::unordered_map<std::string, Mix_Chunk*> sfx_cache;

private:
    static inline bool bgm_loaded = false;
    static inline bool clip_loaded = false;
};