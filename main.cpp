#include <iostream>
#include "glm.hpp"
#include "Engine.h"
#include "EngineUtils.h"
#include "SDL2/SDL.h"
#include "Renderer.h"

int main(int argc, char* argv[]) {
	
	//hw4 old main stuff
	
	//hw5 new main stuff
	Engine engine;
	if (!engine.Init()) return 1;
	engine.Run();
	engine.Shutdown();
	return 0;

}