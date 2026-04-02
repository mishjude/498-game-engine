#pragma once

#include <string>
#include <vector>
#include <SDL.h>
#include <SDL_ttf.h>

class TextDB {
public:
    static bool Init(SDL_Renderer* renderer, const std::string& font_name);
    static void Shutdown();

    static void DrawText(const std::string& text_content, int x, int y);

    static void RenderAll(); // call at end of frame

private:
    struct TextRequest {
        std::string text;
        int x;
        int y;
    };

    static std::vector<TextRequest> requests;

    static SDL_Renderer* renderer;
    static TTF_Font* font;
};