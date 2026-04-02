#ifndef IMAGEDB_H
#define IMAGEDB_H

#include "SDL2/SDL.h"
#include "SDL_image/SDL_image.h"
#include <unordered_map>
#include <string>
#include <iostream>

class ImageDB {
public:
    ImageDB();
    ~ImageDB();

    // Load an image from disk and cache it
    SDL_Texture* LoadTexture(SDL_Renderer* renderer, const std::string& image_name);

    // Get a previously loaded texture (returns nullptr if not loaded)
    SDL_Texture* GetTexture(const std::string& image_name);

    // Free all loaded textures
    void Clear();

private:
    std::unordered_map<std::string, SDL_Texture*> texture_cache;
};

#endif // IMAGEDB_H