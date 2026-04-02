#include <iostream>
#include "glm.hpp"
#include "Engine.h"
#include "EngineUtils.h"
#include "SDL2/SDL.h"
#include "Renderer.h"

int main(int argc, char* argv[]) {
	
	//hw4 old main stuff
	
	//Engine engine;
	////just call game loop
	//engine.GameLoop();
	//return 0;


	//hw5 new main stuff
	//std::cout << "Hello SDL!" << std::endl;

    EngineUtils utils;
    utils.checkResourcesDir();
    utils.checkGameConfigFile();

    Renderer renderer;
    if (!renderer.Init(utils)) {
        return -1;
    }

    bool running = true;
    SDL_Event event;

    while (running) {
        while (Helper::SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                running = false;
        }

        renderer.Clear();
        renderer.Present();
    }

    renderer.Destroy();
    return 0;

}