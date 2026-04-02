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

	Engine engine;
	if (!engine.Init()) return 1;
	engine.Run();
	engine.Shutdown();
	return 0;

}