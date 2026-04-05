#include "AudioDB.h"
#include "AudioHelper.h"
#include <iostream>
#include <filesystem>

bool AudioDB::Init() {
    if (AudioHelper::Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) != 0) {
        std::cout << "Mix_OpenAudio Error: " << Mix_GetError() << std::endl;
        return false;
    }

    AudioHelper::Mix_AllocateChannels(8); // safe default
    return true;
}

void AudioDB::LoadAndPlayBGM(const std::string& name) {
    if (name.empty()) return;

    std::string wav_path = "resources/audio/" + name + ".wav";
    std::string ogg_path = "resources/audio/" + name + ".ogg";

    Mix_Chunk* chunk = nullptr;

    if (std::filesystem::exists(wav_path)) {
        chunk = AudioHelper::Mix_LoadWAV(wav_path.c_str());
    }
    else if (std::filesystem::exists(ogg_path)) {
        chunk = AudioHelper::Mix_LoadWAV(ogg_path.c_str());
    }
    else {
        std::cout << "error: failed to play audio clip " << name;
        exit(0);
    }

    if (!chunk) {
        std::cout << "error: failed to play audio clip " << name;
        exit(0);
    }

    bgm_loaded = true;
    AudioHelper::Mix_PlayChannel(0, chunk, -1);
}

void AudioDB::LoadAndPlayClip(const std::string& name) {
    if (name.empty()) return;

    std::string wav_path = "resources/audio/" + name + ".wav";
    std::string ogg_path = "resources/audio/" + name + ".ogg";

    Mix_Chunk* chunk = nullptr;

    if (std::filesystem::exists(wav_path)) {
        chunk = AudioHelper::Mix_LoadWAV(wav_path.c_str());
    }
    else if (std::filesystem::exists(ogg_path)) {
        chunk = AudioHelper::Mix_LoadWAV(ogg_path.c_str());
    }
    else {
        std::cout << "error: failed to play audio clip " << name;
        exit(0);
    }

    if (!chunk) {
        std::cout << "error: failed to play audio clip " << name;
        exit(0);
    }

    clip_loaded = true;
    AudioHelper::Mix_PlayChannel(0, chunk, 0);
}

void AudioDB::StopBGM() {
    if (bgm_loaded) {
        AudioHelper::Mix_HaltChannel(0);
        bgm_loaded = false;
    }
}

void AudioDB::Shutdown() {
    AudioHelper::Mix_CloseAudio();
}