#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include "Engine.h"
#include "MapHeader.h"
#include "EngineUtils.h"
#include "TextDB.h"
#include "AudioDB.h"
#include "AudioHelper.h"
#include "Input.h"

static SceneDB* g_scene = nullptr;
Engine* Engine::instance = nullptr;

bool Engine::Init() {
	instance = this;
	L = luaL_newstate();
	luaL_openlibs(L);

	luabridge::getGlobalNamespace(L)
		.beginNamespace("Debug")
		.addFunction("Log", &ComponentDB::CppLog)
		.addFunction("LogError", &ComponentDB::CppLogError)
		.endNamespace();

	luabridge::getGlobalNamespace(L)
		.beginClass<Modded_Actor>("Actor")
		.addFunction("GetName", &Modded_Actor::GetName)
		.addFunction("GetID", &Modded_Actor::GetID)
		.addFunction("GetComponentByKey", &Modded_Actor::GetComponentByKey)
		.addFunction("GetComponent", &Modded_Actor::GetComponent)
		.addFunction("GetComponents", &Modded_Actor::GetComponents)
		.endClass();

	luabridge::getGlobalNamespace(L)
		.beginNamespace("Actor")
		.addFunction("Find", &Engine::FindActor)
		.addFunction("FindAll", &Engine::FindAllActors)
		.endNamespace();

	scene_check.SetLuaState(L);
	template_check.SetLuaState(L);

	engine_check.checkResourcesDir();
	engine_check.checkGameConfigFile();
	template_check.LoadTemplates();
	scene_check.loadInitialScene();

	g_scene = &scene_check;

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
		std::cout << "SDL_Init Error: " << SDL_GetError() << std::endl;
		return false;
	}

	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		std::cout << "IMG_Init Error: " << IMG_GetError() << std::endl;
		return false;
	}

	window = Helper::SDL_CreateWindow(engine_check.actual_game_title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		engine_check.actual_cam_width, engine_check.actual_cam_height, SDL_WINDOW_SHOWN);
	if (!window) {
		std::cout << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
		return false;
	}

	renderer = Helper::SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!renderer) {
		std::cout << "SDL_CreateRenderer Error: " << SDL_GetError() << std::endl;
		return false;
	}
	
	InitializeScene();

	if (!AudioDB::Init()) {
		return false;
	}
	return true;

}

luabridge::LuaRef Engine::FindActor(lua_State* L, const std::string& name)
{
	for (auto& actorPtr : instance->scene_check.actual_actors)
	{
		if (actorPtr->actor_name == name)
			return luabridge::LuaRef(L, actorPtr.get());
	}

	return luabridge::LuaRef(L);
}

luabridge::LuaRef Engine::FindAllActors(lua_State* L, const std::string& name)
{

	luabridge::LuaRef table = luabridge::newTable(L);

	int index = 1;
	for (auto& actorPtr : instance->scene_check.actual_actors)
	{
		if (actorPtr->actor_name == name)
			table[index++] = actorPtr.get();
	}

	return table;
}

void Engine::RunOnStart()
{
	for (const std::unique_ptr<Modded_Actor>& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();
		// build sorted keys per actor
		std::vector<std::string> keys;
		keys.reserve(actor->components.size());

		for (auto& [key, comp] : actor->components)
			keys.push_back(key);

		std::sort(keys.begin(), keys.end());

		for (const auto& key : keys)
		{
			auto it = actor->components.find(key);
			if (it == actor->components.end())
				continue;

			luabridge::LuaRef& comp = *it->second;

			luabridge::LuaRef func = comp["OnStart"];
			if (func.isFunction())
			{
				func(comp, comp);
			}
		}
	}
}

void Engine::Run() {
	RunOnStart();
	running = true;
	SDL_Event e;

	// --- Intro sequence ---
	while (!intro_textures.empty()) {
		while (Helper::SDL_PollEvent(&e)) {
			if (e.type == SDL_QUIT) running = false;
			Input::ProcessEvent(e);
		}

		Input::LateUpdate(); // finalize key states for intro
	}

	// --- First frame update BEFORE rendering frame 0 ---
	while (Helper::SDL_PollEvent(&e)) {
		if (e.type == SDL_QUIT) running = false;
		Input::ProcessEvent(e);
	}

	Update();            // move player + NPCs before first render
	Input::LateUpdate(); // finalize input states

	// --- Render first frame ---
	SDL_SetRenderDrawColor(renderer,
		engine_check.clear_r,
		engine_check.clear_g,
		engine_check.clear_b,
		255);
	SDL_RenderClear(renderer);


	SDL_RenderSetScale(renderer, 1, 1);
	RenderActors();
	SDL_RenderSetScale(renderer, 1.0f, 1.0f);
	TextDB::RenderAll();
	Helper::SDL_RenderPresent(renderer);

	// --- Main game loop ---
	while (running) {

		// Poll events
		while (Helper::SDL_PollEvent(&e)) {
			if (e.type == SDL_QUIT) running = false;
			Input::ProcessEvent(e);
		}

		// Clear screen
		SDL_SetRenderDrawColor(renderer,
			engine_check.clear_r,
			engine_check.clear_g,
			engine_check.clear_b,
			255);
		SDL_RenderClear(renderer);

		// Update actors and input
		Update();
		Input::LateUpdate();

		if (!game_over) {

			SDL_RenderSetScale(renderer, 1, 1);
			RenderActors();
			SDL_RenderSetScale(renderer, 1.0f, 1.0f);
			TextDB::RenderAll();
			Helper::SDL_RenderPresent(renderer);
		}
	}
}

void Engine::Shutdown() {
	for (SDL_Texture* tex : intro_textures) {
		SDL_DestroyTexture(tex);
	}
	intro_textures.clear();

	if (renderer) SDL_DestroyRenderer(renderer);
	if (window) SDL_DestroyWindow(window);

	IMG_Quit();
	SDL_Quit();

	AudioDB::Shutdown();
}

void Engine::InitializeScene()
{
	scene_check.sorted_actors_by_id.clear();
	for (const std::unique_ptr<Modded_Actor>& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();
		scene_check.sorted_actors_by_id.push_back(actor);

		std::vector<std::string> keys;
		keys.reserve(actor->components.size());

		for (auto& [key, comp] : actor->components)
			keys.push_back(key);

		std::sort(keys.begin(), keys.end());

		for (auto& key : keys)
		{
			auto it = actor->components.find(key);
			if (it == actor->components.end())
				continue;

			luabridge::LuaRef& comp = *it->second;

			luabridge::LuaRef func = comp["OnStart"];
			if (func.isFunction())
			{
				start_queue.push_back({ actor, key });
			}
		}
	}

	std::sort(scene_check.sorted_actors_by_id.begin(), scene_check.sorted_actors_by_id.end(), [](const Modded_Actor* a, const Modded_Actor* b) {
		return a->id < b->id;
		});

}

void Engine::Update()
{
	if (game_over) return;

	//player input -- todo: handled via lua 
	
	

	//update actors -- todo: handled via lua
	for (const std::unique_ptr<Modded_Actor>& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();

	}

	
}


void Engine::RenderActors()
{
	std::sort(scene_check.sorted_actors_by_id.begin(),
		scene_check.sorted_actors_by_id.end(),
		[&](Modded_Actor* a, Modded_Actor* b)
		{
			// 1. render_order priority
			

			// 2. DEPTH = "feet position"
			

			// 3. tie-break
			return a->id < b->id;
		});

	uint64_t current_frame = Helper::GetFrameNumber();
	for (Modded_Actor* actor : scene_check.sorted_actors_by_id)
	{
		//if there is no view image , skip rendering this actor
		
		//LOAD TEXTURE
		SDL_Texture* tex = image_check.GetTexture("placeholder");
		if (!tex) continue;
		float tex_w, tex_h;
		Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

		//adjust pivots - UPDATES BASED ON LUA STUFF
		/*float pivot_x = actor->view_pivot_offset.x >= 0 ? actor->view_pivot_offset.x : tex_w * 0.5f;
		float pivot_y = actor->view_pivot_offset.y >= 0 ? actor->view_pivot_offset.y : tex_h * 0.5f;
		float scaled_pivot_x = pivot_x * glm::abs(actor->transform_scale.x);
		float scaled_pivot_y = pivot_y * glm::abs(actor->transform_scale.y);

		float screen_x = actor->transform_position.x;
		float screen_y = actor->transform_position.y;


		SDL_FRect dst;
		dst.x = screen_x - scaled_pivot_x;
		dst.y = screen_y - scaled_pivot_y;
		dst.w = tex_w * glm::abs(actor->transform_scale.x);
		dst.h = tex_h * glm::abs(actor->transform_scale.y);

		SDL_FPoint pivot = {pivot_x, pivot_y};

		SDL_RendererFlip flip = SDL_FLIP_NONE;
		if (actor->transform_scale.x < 0) flip = (SDL_RendererFlip)(flip | SDL_FLIP_HORIZONTAL);
		if (actor->transform_scale.y < 0) flip = (SDL_RendererFlip)(flip | SDL_FLIP_VERTICAL);

		Helper::SDL_RenderCopyEx(
			actor->id,
			actor->actor_name,
			renderer,
			tex,
			nullptr,
			&dst,
			actor->transform_rotation_degrees,
			&pivot,
			flip
		);*/

		//base implmentation for building purposes
		float pivot_x = tex_w * 0.5f;
		float pivot_y = tex_h * 0.5f;
		float scaled_pivot_x = pivot_x;
		float scaled_pivot_y = pivot_y;

		float screen_x = 0;
		float screen_y = 0;


		SDL_FRect dst;
		dst.x = screen_x - scaled_pivot_x;
		dst.y = screen_y - scaled_pivot_y;
		dst.w = tex_w;
		dst.h = tex_h;

		SDL_FPoint pivot = { pivot_x, pivot_y };

		SDL_RendererFlip flip = SDL_FLIP_NONE;

		Helper::SDL_RenderCopyEx(
			actor->id,
			actor->actor_name,
			renderer,
			tex,
			nullptr,
			&dst,
			0.0f,
			&pivot,
			flip
		);
	}
}

