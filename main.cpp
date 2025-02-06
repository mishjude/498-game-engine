#include <iostream>
#include "glm.hpp"
#include "Engine.h"
#include "EngineUtils.h"

int main() {
	EngineUtils engine_check;

	engine_check.checkResourcesDir();
	engine_check.checkGameConfigFile();
	engine_check.loadGameConfig();
	Engine engine;
	engine.GameLoop();

	return 0;
}