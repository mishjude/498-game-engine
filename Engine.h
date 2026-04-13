#pragma once
#include <vector>
#include <unordered_map>
#include <deque>

#include "glm.hpp"
#include "rapidjson/document.h"
#include "EngineUtils.h"
#include "SceneDB.h"
#include "TemplateDB.h"
#include "ImageDB.h"
#include "SDL_image/SDL_image.h"
#include "SDL_mixer/SDL_mixer.h"
#include "Helper.h"
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include "ComponentDB.h"



class Engine
{
public:
	Engine()
		: template_check("resources/actor_templates/"),
		scene_check(&template_check)
	{
	}

	//sdl integration 
	bool Init();
	void Run();
	void Shutdown();
	void InitializeScene();
	void Update();

	//lua
	void RunOnStart();
	static luabridge::LuaRef FindActor(lua_State* L, const std::string& name);
	static luabridge::LuaRef FindAllActors(lua_State* L, const std::string& name);

private:
	//lua 
	lua_State* L = nullptr;
	std::vector<PendingStart> start_queue;
	bool first_frame = true;
	static Engine* instance;

	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	std::vector<SDL_Texture*> intro_textures; // cache for intro images
	void RenderActors();
	EngineUtils engine_check;
	TemplateDB template_check;
	SceneDB scene_check;
	ImageDB image_check;
	bool running = true;
	bool game_over = false;
};
