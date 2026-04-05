#include "TextDB.h"
#include <iostream>
#include "Helper.h"

std::vector<TextDB::TextRequest> TextDB::requests;
SDL_Renderer* TextDB::renderer = nullptr;
TTF_Font* TextDB::font = nullptr;

bool TextDB::Init(SDL_Renderer* rend, const std::string& font_name) {
    renderer = rend;

    if (TTF_Init() == -1) {
        std::cout << "TTF_Init Error: " << TTF_GetError() << std::endl;
        return false;
    }

    if (font_name.empty()) {
        font = nullptr;
        return true;
    }

    std::string path = "resources/fonts/" + font_name + ".ttf";

    font = TTF_OpenFont(path.c_str(), 16);
    if (!font) {
        std::cout << "error: font " << font_name << " missing";
        exit(0);
    }

    return true;
}

void TextDB::Shutdown() {
    if (font) {
        TTF_CloseFont(font);
        font = nullptr;
    }

    TTF_Quit();
}

void TextDB::DrawText(const std::string& text_content, int x, int y) {
    requests.push_back({ text_content, x, y });
}

void TextDB::RenderAll() {
    if (!requests.empty() && !font) {
        std::cout << "error: text render failed. No font configured";
        exit(0);
    }

    SDL_Color white = { 255, 255, 255, 255 };

    for (const TextRequest& req : requests) {
        SDL_Surface* surface = TTF_RenderText_Solid(font, req.text.c_str(), white);
        if (!surface) {
            std::cout << "TTF_RenderText_Solid Error: " << TTF_GetError() << std::endl;
            exit(0);
        }

        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);

        if (!texture) {
            std::cout << "SDL_CreateTextureFromSurface Error: " << SDL_GetError() << std::endl;
            exit(0);
        }

        float w, h;
        Helper::SDL_QueryTexture(texture, &w, &h);

        SDL_FRect dst = {
        static_cast<float>(req.x),
        static_cast<float>(req.y),
        static_cast<float>(w),
        static_cast<float>(h)
            };
        Helper::SDL_RenderCopy(renderer, texture, nullptr, &dst);

        SDL_DestroyTexture(texture);
    }
    requests.clear();
}