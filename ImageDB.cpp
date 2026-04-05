#include "ImageDB.h"
#include <filesystem>

ImageDB::ImageDB() {}

ImageDB::~ImageDB() {
    Clear();
}

SDL_Texture* ImageDB::LoadTexture(SDL_Renderer* renderer, const std::string& image_name) {
    // If already loaded, return the cached texture
    if (texture_cache.find(image_name) != texture_cache.end()) {
        return texture_cache[image_name];
    }

    // Build path to resources/images/
    std::string path = "resources/images/" + image_name + ".png";

    if (!std::filesystem::exists(path)) {
        std::cout << "Missing image " << image_name << std::endl;
        exit(0);
    }

    SDL_Texture* texture = IMG_LoadTexture(renderer, path.c_str());
    if (!texture) {
        std::cout << "Failed to load texture " << image_name << ": " << IMG_GetError() << std::endl;
        exit(0);
    }

    // Cache it and return
    texture_cache[image_name] = texture;
    return texture;
}

SDL_Texture* ImageDB::GetTexture(const std::string& image_name) {
    auto it = texture_cache.find(image_name);
    if (it != texture_cache.end()) {
        return it->second;
    }
    return nullptr;
}

void ImageDB::Clear() {
    for (auto& pair : texture_cache) {
        if (pair.second) {
            SDL_DestroyTexture(pair.second);
        }
    }
    texture_cache.clear();
}