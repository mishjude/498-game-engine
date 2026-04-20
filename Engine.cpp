#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include <filesystem>
#include "Engine.h"
#include "MapHeader.h"
#include "EngineUtils.h"
#include "TextDB.h"
#include "AudioDB.h"
#include "AudioHelper.h"
#include "SceneDB.h"
#include "Input.h"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"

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
		.addFunction("SetPosition", &Modded_Actor::SetPosition)
		.addFunction("GetX", &Modded_Actor::GetX)
		.addFunction("GetY", &Modded_Actor::GetY)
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

	for (auto& file : std::filesystem::directory_iterator("resources/images"))
	{
		if (!file.is_regular_file()) continue;

		std::string path = file.path().string();
		std::string name = file.path().stem().string(); // "player"

		SDL_Surface* surface = IMG_Load(path.c_str());
		if (!surface)
		{
			std::cout << "IMG_Load failed: " << IMG_GetError() << "\n";
			continue;
		}

		SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);
		SDL_FreeSurface(surface);

		if (!tex)
		{
			std::cout << "CreateTexture failed: " << SDL_GetError() << "\n";
			continue;
		}

		textureDB[name] = tex;
		textureAssets.push_back(name);

		std::cout << "Loaded texture: " << name << "\n";
	}
	

	assetRoot = std::make_unique<AssetNode>();
	assetRoot->name = "Resources";
	assetRoot->isFolder = true;
	BuildAssetTreeFromDisk();

	InitializeScene();

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();

	ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer2_Init(renderer);

	luabridge::getGlobalNamespace(L)
		.beginNamespace("Input")
		.addFunction("IsKeyDown", &Input::IsKeyDownString)
		.addFunction("IsKeyPressed", &Input::IsKeyPressedString)
		.addFunction("IsKeyReleased", &Input::IsKeyReleasedString)
		.endNamespace();

	if (!AudioDB::Init()) {
		return false;
	}
	return true;

	


}

Modded_Actor* Engine::FindActor(const std::string& name)
{
	for (const auto& actorPtr : g_scene->actual_actors)
	{
		if (actorPtr->actor_name == name)
		{
			return actorPtr.get();
		}
	}

	return nullptr;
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
			try
			{
				func(comp);  // <-- usually ONLY 1 arg ("self")
			}
			catch (const luabridge::LuaException& e)
			{
				std::cout
					<< "[Lua Error] Actor: " << actor->actor_name
					<< " Component: " << key
					<< "\n"
					<< e.what() << "\n";
			}
		}
	}
}

void Engine::BuildAssetTreeFromDisk()
{
	for (auto& file : std::filesystem::recursive_directory_iterator("resources"))
	{
		if (!file.is_regular_file())
			continue;

		auto node = std::make_unique<AssetNode>();

		node->name = file.path().filename().string();
		node->fullPath = file.path().string();
		node->isFolder = false;

		std::string ext = file.path().extension().string();

		if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
			node->type = AssetType::Image;
		else if (ext == ".wav" || ext == ".mp3")
			node->type = AssetType::Audio;
		else if (ext == ".lua")
			node->type = AssetType::Script;
		else
			node->type = AssetType::Unknown;

		node->parent = assetRoot.get();
		assetRoot->children.push_back(std::move(node));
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
			ImGui_ImplSDL2_ProcessEvent(&e);
		}

		ImGui_ImplSDL2_NewFrame();
		ImGui_ImplSDLRenderer2_NewFrame();
		ImGui::NewFrame();

		DrawEditorUI();

		if (isPlaying && !wasPlayingLastFrame)
		{
			for (auto& actorPtr : scene_check.actual_actors)
			{
				auto* actor = actorPtr.get();

				if (actor->hasRigidBody)
				{
					actor->rigidbody.velocityY = 0.0f;
					//actor->rigidbody.isGrounded = true;
				}
			}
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
			ImGui::Render();
			ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);

			Helper::SDL_RenderPresent(renderer);
		}

		wasPlayingLastFrame = isPlaying;
	}
}

void Engine::DrawEditorUI()
{
	ImGui::SetNextWindowContentSize(ImVec2(0, 0));
	ImGui::BeginMainMenuBar();
	if (ImGui::BeginMenu("File"))
	{
		if (ImGui::MenuItem("Play")) {}
		if (ImGui::MenuItem("Stop")) {}
		if (ImGui::MenuItem("Save Scene")) {}
		ImGui::EndMenu();
	}

	if (ImGui::Button(isPlaying ? "Stop" : "Play"))
	{
		if (!isPlaying)
		{
			// ENTER PLAY MODE
			BackupScene();
			isPlaying = true;
		}
		else
		{
			// EXIT PLAY MODE
			isPlaying = false;
			RestoreScene();
		}
	}

	ImGui::Text(isPlaying ? "PLAY MODE" : "EDIT MODE");
	ImGui::EndMainMenuBar();

	ImGui::Begin("Hierarchy");

	if (ImGui::Button("+ Add Actor"))
	{
		auto newActor = std::make_unique<Modded_Actor>();

		newActor->id = (int)scene_check.actual_actors.size();
		newActor->actor_name = "Actor";

		Modded_Actor* actor = newActor.get();
		

		newActor->sprite.transform.x = 0.0f;
		newActor->sprite.transform.y = 0.0f;

		scene_check.actual_actors.push_back(std::move(newActor));
		selectedActor = scene_check.actual_actors.back().get();
		scene_check.sorted_actors_by_id.push_back(actor);
	}

	for (auto& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();

		bool isSelected = (selectedActor == actor);

		ImGui::PushID(actor);

		if (renamingActor == actor)
		{
			// TEXT INPUT MODE (rename)
			strcpy_s(renameBuffer, actor->actor_name.c_str());

			if (ImGui::InputText("##rename", renameBuffer, sizeof(renameBuffer),
				ImGuiInputTextFlags_EnterReturnsTrue))
			{
				actor->actor_name = renameBuffer;
				renamingActor = nullptr;
			}

			// click away to finish rename
			if (!ImGui::IsItemActive() && ImGui::IsMouseClicked(0))
			{
				actor->actor_name = renameBuffer;
				renamingActor = nullptr;
			}
		}
		else
		{
			// NORMAL SELECT MODE
			if (ImGui::Selectable(actor->actor_name.c_str(), isSelected))
			{
				selectedActor = actor;
			}

			// DOUBLE CLICK TO RENAME
			if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
			{
				renamingActor = actor;
			}
		}

		ImGui::PopID();
	}

	ImGui::End();

	ImGui::Begin("Inspector");

	if (selectedActor)
	{
		ImGui::Text("Actor: %s", selectedActor->actor_name.c_str());
		ImGui::Text("ID: %d", selectedActor->id);

		ImGui::Separator();

		// ======================
		// TRANSFORM (fake but useful)
		// ======================
		ImGui::Text("Transform");

		// If you have real fields later, replace these
		ImGui::DragFloat("X", &selectedActor->sprite.transform.x, 1.0f);
		ImGui::DragFloat("Y", &selectedActor->sprite.transform.y, 1.0f);

		if (ImGui::Button("Delete Actor"))
		{
			actorToDelete = selectedActor;
		}

		// ======================
		// TEXTURE / IMAGE SYSTEM
		// ======================
		if (selectedActor->hasSpriteRenderer)
		{
			ImGui::Separator();
			ImGui::Text("Sprite Renderer");

			if (ImGui::Button("Remove SpriteRenderer"))
			{
				selectedActor->hasSpriteRenderer = false;
				selectedActor->sprite.texture = "placeholder";
			}
			// texture picker
			ImGui::Text("Sprite:");

			ImGui::Button("Drop Image Here", ImVec2(200, 50));

			if (ImGui::BeginDragDropTarget())
			{
				if (const ImGuiPayload* payload =
					ImGui::AcceptDragDropPayload("ASSET_NODE"))
				{
					const AssetDragPayload* data =
						(const AssetDragPayload*)payload->Data;

					AssetNode* dropped = data->node;

					// ONLY accept images
					if (dropped && dropped->type == AssetType::Image)
					{
						std::string key = std::filesystem::path(dropped->fullPath).stem().string();
						selectedActor->sprite.texture = key;
						std::string texName = selectedActor->sprite.texture;
						SDL_Texture* tex = textureDB[texName];
						float tex_w, tex_h;
						Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);
						selectedActor->collider.width = tex_w;
						selectedActor->collider.height = tex_h;
					}
				}

				ImGui::EndDragDropTarget();
			}

			ImGui::DragFloat2("Sprite Offset", &selectedActor->sprite.transform.x, 1.0f);
		}

		//rigidbody 
		if (selectedActor->hasRigidBody)
		{
			ImGui::Separator();
			ImGui::Text("Rigidbody");

			ImGui::DragFloat("Gravity", &selectedActor->rigidbody.gravity, 0.01f);
			ImGui::DragFloat("Velocity Y", &selectedActor->rigidbody.velocityY, 0.1f);

			ImGui::Checkbox("Kinematic", &selectedActor->rigidbody.isKinematic);

			if (ImGui::Button("Reset Velocity"))
			{
				selectedActor->rigidbody.velocityY = 0;
				//selectedActor->rigidbody.isGrounded = true;
			}
			if (ImGui::Button("Remove Rigidbody"))
			{
				selectedActor->hasRigidBody = false;
				selectedActor->rigidbody = {};
			}
		}

		//particle system
		if (selectedActor->hasParticleSystem)
		{
			ImGui::Separator();
			ImGui::Text("Particle System");

			ImGui::DragInt("Emission Rate", &selectedActor->particlesys.emissionRate, 1, 0, 500);

			ImGui::DragFloat("Speed", &selectedActor->particlesys.speed, 0.01f, 0.0f, 20.0f);

			// ADD THIS NEW FIELD:
			ImGui::DragFloat("Particle Life Decay", &selectedActor->particlesys.decayRate, 0.001f, 0.0f, 1.0f);

			ImGui::Text("Active Particles: %zu", selectedActor->particles.size());

			if (ImGui::Button("Clear Particles"))
			{
				selectedActor->particles.clear();
			}

			if (ImGui::Button("Remove ParticleSystem"))
			{
				selectedActor->hasParticleSystem = false;
				selectedActor->particles.clear();
			}
		}

		if (selectedActor->hasScript) {
			ImGui::Separator();
			ImGui::Text("Scripts");

			ImGui::Button("Drop Script Here", ImVec2(200, 50));

			if (ImGui::BeginDragDropTarget())
			{
				if (const ImGuiPayload* payload =
					ImGui::AcceptDragDropPayload("ASSET_NODE"))
				{
					AssetNode* dropped = *(AssetNode**)payload->Data;

					if (dropped && dropped->type == AssetType::Script)
					{
						AddScriptToActor(selectedActor, dropped->fullPath);
					}
				}
				ImGui::EndDragDropTarget();
			}
		}

		if (selectedActor->hasAudio)
		{
			ImGui::Separator();
			ImGui::Text("Audio Component");

			// ---------------------------
			// DRAG & DROP FIELD (CLIP)
			// ---------------------------
			ImGui::Text("Clip:");

			ImGui::Button(selectedActor->audio.clipName.empty()
				? "Drop Audio Here"
				: selectedActor->audio.clipName.c_str(),
				ImVec2(200, 40));

			if (ImGui::BeginDragDropTarget())
			{
				if (const ImGuiPayload* payload =
					ImGui::AcceptDragDropPayload("ASSET_NODE"))
				{
					AssetNode* dropped = *(AssetNode**)payload->Data;

					if (dropped && dropped->type == AssetType::Audio)
					{
						selectedActor->audio.clipName = dropped->name;
					}
				}
				ImGui::EndDragDropTarget();
			}

			// ---------------------------
			// EDITABLE FIELDS
			// ---------------------------
			ImGui::DragFloat("Volume", &selectedActor->audio.volume, 0.01f, 0.0f, 1.0f);
			ImGui::Checkbox("Loop", &selectedActor->audio.loop);
			ImGui::Checkbox("Play On Start", &selectedActor->audio.playOnStart);

			// ---------------------------
			// DEBUG BUTTON (optional)
			// ---------------------------
			if (ImGui::Button("Debug Print Audio"))
			{
				std::cout << "Audio Clip: "
					<< selectedActor->audio.clipName
					<< " Volume: "
					<< selectedActor->audio.volume
					<< "\n";
			}
		}

		if (selectedActor->hasBoxCollider)
		{
			ImGui::Separator();
			ImGui::Text("Box Collider");

			if (ImGui::Button("Remove Box Collider"))
			{
				selectedActor->hasBoxCollider = false;
				selectedActor->collider = {};
			}

			ImGui::Checkbox("Is Trigger", &selectedActor->collider.isTrigger);

			ImGui::DragFloat("Offset X", &selectedActor->collider.offsetX, 0.1f);
			ImGui::DragFloat("Offset Y", &selectedActor->collider.offsetY, 0.1f);

			ImGui::DragFloat("Width", &selectedActor->collider.width, 1.0f, 0.0f, 10000.0f);
			ImGui::DragFloat("Height", &selectedActor->collider.height, 1.0f, 0.0f, 10000.0f);

			ImGui::Checkbox("Debug Draw", &selectedActor->collider.debugDraw);
		}
		
		// ======================
		// LUA COMPONENTS
		// ======================
		ImGui::Separator();
		ImGui::Text("Components");
		if (selectedActor && !selectedActor->components.empty())
		{
			for (auto& [key, compPtr] : selectedActor->components)
			{
				if (compPtr == nullptr) continue;
				if (ImGui::CollapsingHeader(key.c_str()))
				{
					luabridge::LuaRef& comp = *compPtr;
					if (comp.isNil())
						continue;

					// Example editable field: message
					if (comp["message"].isString())
					{
						std::string msg = comp["message"].cast<std::string>();

						char buffer[256];
						strcpy_s(buffer, sizeof(buffer), msg.c_str());

						if (ImGui::InputText("message", buffer, 256))
						{
							comp["message"] = std::string(buffer);
						}
					}
				}
			}
		}

		// ======================
		// ADD COMPONENT BUTTON
		// ======================
		if (ImGui::Button("Add Component"))
		{
			// fake for now
			ImGui::OpenPopup("AddComponentPopup");
		}

		if (ImGui::BeginPopup("AddComponentPopup"))
		{
			if (ImGui::MenuItem("SpriteRenderer"))
			{
				selectedActor->hasSpriteRenderer = true;
				// IMPORTANT: initialize default sprite data
				selectedActor->sprite.texture = "placeholder";
				selectedActor->sprite.transform = { 0.0f, 0.0f };
			}

			if (ImGui::MenuItem("RigidBody"))
			{
				selectedActor->hasRigidBody = true;
				selectedActor->rigidbody.isGrounded = false;
				selectedActor->rigidbody = {};
			}

			if (ImGui::MenuItem("ParticleSystem"))
			{
				selectedActor->hasParticleSystem = true;
				selectedActor->particles.clear();
			}

			if (ImGui::MenuItem("Script")) {
				selectedActor->hasScript = true;
			}

			if (ImGui::MenuItem("Audio"))
			{
				selectedActor->hasAudio = true;
				selectedActor->audio = {};
			}

			if (ImGui::MenuItem("BoxCollider"))
			{
				selectedActor->hasBoxCollider = true;
				selectedActor->collider = {};
			}

			ImGui::EndPopup();
		}
	}

	ImGui::End();

	ImGui::Begin("Assets");

	// ============================
	// NEW FOLDER BUTTON
	// ============================
	if (ImGui::Button("New Folder"))
	{
		auto folder = std::make_unique<AssetNode>();
		folder->name = "New Folder";
		folder->isFolder = true;
		folder->parent = assetRoot.get();

		assetRoot->children.push_back(std::move(folder));
	}


	
	// ============================
	// DRAW TREE
	// ============================
	DrawAssetNode(assetRoot.get());

	ImGui::End();

}

void Engine::AddScriptToActor(Modded_Actor* actor, const std::string& path)
{
	if (!actor) return;

	lua_State* L = this->L;

	// Load script file
	if (luaL_dofile(L, path.c_str()) != LUA_OK)
	{
		std::cout << "Lua error: " << lua_tostring(L, -1) << "\n";
		lua_pop(L, 1);
		return;
	}

	// Expect script returns a table
	luabridge::LuaRef comp = luabridge::LuaRef::fromStack(L, -1);
	lua_pop(L, 1);

	if (!comp.isTable())
	{
		std::cout << "Script did not return a table!\n";
		return;
	}

	// Give component a reference to its actor
	comp["actor"] = actor;

	// Use filename as key
	std::string key = std::filesystem::path(path).stem().string();

	actor->components[key] = std::make_unique<luabridge::LuaRef>(comp);

	std::cout << "Attached script: " << key << "\n";
}

SDL_Texture* Engine::GetAssetIcon(AssetNode* node)
{
	if (node->isFolder)
		return textureDB["folder_icon"];

	// crude example: image preview based on file type
	if (node->name.size() >= 4 &&
		node->name.substr(node->name.size() - 4) == ".png")
		return textureDB[node->name]; // or cached preview

	return textureDB["file_icon"];
}

void Engine::DrawAssetNode(AssetNode* node)
{
	ImGui::PushID(node);

	AssetNode* ptr = node;

	// =========================
	// DISPLAY LINE (ONLY ONE PER NODE)
	// =========================

	bool isFolder = node->isFolder;
	bool open = false;

	// FOLDER
	if (isFolder)
	{
		SDL_Texture* icon = GetAssetIcon(node);

		ImGui::AlignTextToFramePadding();

		ImGui::Image((ImTextureID)icon, ImVec2(16, 16));
		ImGui::SameLine();

		bool open = false;

		// =========================
		// RENAMING MODE
		// =========================
		if (node->isRenaming)
		{
			ImGui::SetNextItemWidth(150);

			strcpy_s(node->renameBuffer, node->name.c_str());

			if (ImGui::InputText("##rename", node->renameBuffer, 256,
				ImGuiInputTextFlags_EnterReturnsTrue))
			{
				node->name = node->renameBuffer;
				node->isRenaming = false;
			}

			if (!ImGui::IsItemActive() && ImGui::IsMouseClicked(0))
			{
				node->name = node->renameBuffer;
				node->isRenaming = false;
			}
		}
		else
		{
			// NORMAL TREE NODE
			open = ImGui::TreeNodeEx(
				node,
				ImGuiTreeNodeFlags_OpenOnArrow |
				ImGuiTreeNodeFlags_SpanAvailWidth |
				ImGuiTreeNodeFlags_SpanFullWidth,
				"%s", node->name.c_str()
			);

			// DOUBLE CLICK TO RENAME
			if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
			{
				node->isRenaming = true;
				strcpy_s(node->renameBuffer, node->name.c_str());
			}
		}

		// =========================
		// RIGHT CLICK MENU
		// =========================
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::MenuItem("Rename"))
			{
				node->isRenaming = true;
				strcpy_s(node->renameBuffer, node->name.c_str());
			}

			if (ImGui::MenuItem("New Folder"))
			{
				auto child = std::make_unique<AssetNode>();
				child->name = "New Folder";
				child->isFolder = true;
				child->parent = node;
				node->children.push_back(std::move(child));
			}

			if (ImGui::MenuItem("Delete"))
			{
				DeleteNode(node);
				ImGui::PopID();
				return;
			}

			ImGui::EndPopup();
		}

		// =========================
		// DRAG SOURCE
		// =========================
		if (ImGui::BeginDragDropSource())
		{
			ImGui::SetDragDropPayload("ASSET_NODE", &node, sizeof(AssetNode*));
			ImGui::Text("%s", node->name.c_str());
			ImGui::EndDragDropSource();
		}

		// =========================
		// DROP TARGET
		// =========================
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload =
				ImGui::AcceptDragDropPayload("ASSET_NODE"))
			{
				AssetNode* dragged = *(AssetNode**)payload->Data;
				MoveNode(dragged, node);
			}
			ImGui::EndDragDropTarget();
		}

		// =========================
		// CHILDREN
		// =========================
		if (open)
		{
			for (auto& child : node->children)
				DrawAssetNode(child.get());

			ImGui::TreePop();
		}
	}

	// =========================
	// FILE NODE
	// =========================
	else
	{
		SDL_Texture* icon = GetAssetIcon(node);

		ImGui::AlignTextToFramePadding();

		ImGui::Image((ImTextureID)icon, ImVec2(16, 16));
		ImGui::SameLine();

		// =========================
		// RENAMING MODE
		// =========================
		if (node->isRenaming)
		{
			ImGui::SetNextItemWidth(150);

			strcpy_s(node->renameBuffer, node->name.c_str());

			if (ImGui::InputText("##rename", node->renameBuffer, 256,
				ImGuiInputTextFlags_EnterReturnsTrue))
			{
				node->name = node->renameBuffer;
				node->isRenaming = false;
			}

			if (!ImGui::IsItemActive() && ImGui::IsMouseClicked(0))
			{
				node->name = node->renameBuffer;
				node->isRenaming = false;
			}
		}
		else
		{
			// NORMAL SELECTABLE
			ImGui::Selectable(node->name.c_str());

			// DOUBLE CLICK TO RENAME
			if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
			{
				node->isRenaming = true;
				strcpy_s(node->renameBuffer, node->name.c_str());
			}
		}

		// =========================
		// RIGHT CLICK MENU
		// =========================
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::MenuItem("Rename"))
			{
				node->isRenaming = true;
				strcpy_s(node->renameBuffer, node->name.c_str());
			}

			if (ImGui::MenuItem("Delete"))
			{
				DeleteNode(node);
				ImGui::PopID();
				return;
			}

			ImGui::EndPopup();
		}

		// =========================
		// DRAG SOURCE
		// =========================
		if (ImGui::BeginDragDropSource())
		{
			ImGui::SetDragDropPayload("ASSET_NODE", &node, sizeof(AssetNode*));
			ImGui::Text("%s", node->name.c_str());
			ImGui::EndDragDropSource();
		}
}

	ImGui::PopID();
}

void Engine::MoveNode(AssetNode* dragged, AssetNode* newParent)
{
	if (!dragged || !newParent || !newParent->isFolder)
		return;

	// prevent self-containment
	for (AssetNode* p = newParent; p; p = p->parent)
	{
		if (p == dragged)
			return;
	}

	std::unique_ptr<AssetNode> extracted;

	// 1. find + extract unique_ptr from old parent
	if (dragged->parent)
	{
		auto& siblings = dragged->parent->children;

		for (auto it = siblings.begin(); it != siblings.end(); ++it)
		{
			if (it->get() == dragged)
			{
				extracted = std::move(*it);
				siblings.erase(it);
				break;
			}
		}
	}

	if (!extracted)
		return;

	// 2. reattach safely
	extracted->parent = newParent;
	newParent->children.push_back(std::move(extracted));

	deferredOps.push_back([=]()
		{
			MoveNode(dragged, newParent);
		});

}

bool Engine::IsValidNode(AssetNode* node)
{
	if (!node) return false;

	AssetNode* root = assetRoot.get();

	std::function<bool(AssetNode*)> dfs = [&](AssetNode* n)
		{
			if (n == node) return true;
			for (auto& c : n->children)
				if (dfs(c.get()))
					return true;
			return false;
		};

	return dfs(root);
}

void Engine::DeleteNode(AssetNode* node)
{
	if (!node || !node->parent)
		return;

	// prevent deleting root
	if (node == assetRoot.get())
		return;

	auto& siblings = node->parent->children;

	siblings.erase(
		std::remove_if(
			siblings.begin(),
			siblings.end(),
			[&](std::unique_ptr<AssetNode>& child)
			{
				return child.get() == node;
			}
		),
		siblings.end()
	);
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
	ImGui_ImplSDLRenderer2_Shutdown();
	ImGui_ImplSDL2_Shutdown();
	ImGui::DestroyContext();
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

SDL_FRect Engine::GetColliderWorldRect(Modded_Actor* a)
{
	SDL_FRect r;

	r.x = a->sprite.transform.x + a->collider.offsetX;
	r.y = a->sprite.transform.y + a->collider.offsetY;
	r.w = a->collider.width;
	r.h = a->collider.height;

	return r;
}

void Engine::Update()
{
	if (game_over) return;


	for (auto& op : deferredOps)
		op();

	deferredOps.clear();

	if (dragging && draggingActor)
	{
		if (ImGui::IsMouseDown(0))
		{
			ImVec2 mouse = ImGui::GetMousePos();

			draggingActor->sprite.transform.x = mouse.x - dragOffset.x;
			draggingActor->sprite.transform.y = mouse.y - dragOffset.y;
		}
		else
		{
			dragging = false;
			draggingActor = nullptr;
		}
	}

	if (actorToDelete)
	{
		auto& actors = scene_check.actual_actors;

		actors.erase(
			std::remove_if(actors.begin(), actors.end(),
				[&](const std::unique_ptr<Modded_Actor>& a)
				{
					return a.get() == actorToDelete;
				}),
			actors.end()
		);

		// Clear selection if needed
		if (selectedActor == actorToDelete)
			selectedActor = nullptr;

		actorToDelete = nullptr;

		// Rebuild sorted list
		InitializeScene();
	}

	//player input -- todo: handled via lua
	
	if (!isPlaying)
	{
		return;
	}

	for (auto& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();

		for (auto& [key, compPtr] : actor->components)
		{
			if (!compPtr) continue;

			luabridge::LuaRef& comp = *compPtr;

			luabridge::LuaRef updateFunc = comp["OnUpdate"];
			if (updateFunc.isFunction())
			{
				try
				{
					updateFunc(comp);
				}
				catch (const luabridge::LuaException& e)
				{
					std::cout << "[Lua OnUpdate Error] "
						<< actor->actor_name << " : " << key
						<< "\n" << e.what() << "\n";
				}
			}
		}
	}

	//update actors -- todo: handled via lua
	for (const std::unique_ptr<Modded_Actor>& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();

		if (!actor->hasBoxCollider) continue;
		if (!actor->hasRigidBody) continue; // only dynamic actors move

		if (actorPtr->hasRigidBody)
			//actorPtr->rigidbody.isGrounded = false;

		if (!actor->rigidbody.isKinematic)
		{
			// start tracking when falling begins
			if (!actor->rigidbody.isGrounded)
			{
				if (!actor->rigidbody.trackingFall)
				{
					actor->rigidbody.trackingFall = true;
					actor->rigidbody.fallStartY = actor->sprite.transform.y;
				}

				actor->rigidbody.velocityY += actor->rigidbody.gravity;
			}
			else
			{
				// reset when grounded
				actor->rigidbody.trackingFall = false;
				actor->rigidbody.velocityY = 0;
			}

			actor->sprite.transform.y += actor->rigidbody.velocityY;

			// HARD STOP AFTER 1000px FALL
			if (actor->rigidbody.trackingFall)
			{
				float fallDistance = actor->sprite.transform.y - actor->rigidbody.fallStartY;

				if (fallDistance > 100.0f)
				{
					actor->sprite.transform.y = actor->rigidbody.fallStartY + 100.0f;
					actor->rigidbody.velocityY = 0;
					actor->rigidbody.isGrounded = true;
					actor->rigidbody.trackingFall = false;
				}
			}
		}

		SDL_FRect actorRect = GetColliderWorldRect(actor);

		// 2. COLLIDE AGAINST OTHERS
		for (auto& otherPtr : scene_check.actual_actors)
		{
			Modded_Actor* other = otherPtr.get();

			if (actor == other) continue;
			if (!other->hasBoxCollider) continue;

			SDL_FRect box = GetColliderWorldRect(other);

			if (!SDL_HasIntersectionF(&actorRect, &box))
				continue;

			// ======================
			// TRIGGER
			// ======================
			if (other->collider.isTrigger)
			{
				continue;
			}

			// ======================
			// RESOLVE COLLISION
			// ======================

			if (SDL_HasIntersectionF(&actorRect, &box))
			{
				if (other->collider.isTrigger)
					continue;

				// STOP ALL MOTION
				//actor->rigidbody.velocityX = 0;
				actor->rigidbody.velocityY = 0;
				//actor->rigidbody.isGrounded = true;

				// OPTIONAL: nudge actor out so it doesn't stay stuck inside
				if (actorRect.y + actorRect.h > box.y && actorRect.y < box.y)
				{
					// coming from above or below (vertical collision)
					if (actor->sprite.transform.y < box.y)
						actor->sprite.transform.y = box.y - actor->collider.height;
					else
						actor->sprite.transform.y = box.y + box.h;
				}
				else
				{
					// horizontal collision
					if (actor->sprite.transform.x < box.x)
						actor->sprite.transform.x = box.x - actor->collider.width;
					else
						actor->sprite.transform.x = box.x + box.w;
				}

				// refresh rect after correction
				actorRect = GetColliderWorldRect(actor);
			}
		}

	}

	for (auto& actorPtr : scene_check.actual_actors)
	{
		Modded_Actor* actor = actorPtr.get();

		if (!actor->hasParticleSystem)
			continue;

		auto& ps = actor->particlesys;

		// =========================
		// EMISSION (old-style logic)
		// =========================
		for (int i = 0; i < ps.emissionRate; i++)
		{
			Modded_Actor::Particle p;

			p.pos = {
				actor->sprite.transform.x,
				actor->sprite.transform.y
			};

			// random velocity (simple old-style scatter)
			float angle = (float)(rand() % 360) * 3.14159f / 180.0f;
			float speed = ps.speed * ((rand() % 100) / 100.0f);

			p.vel = {
				cos(angle) * speed,
				sin(angle) * speed
			};

			p.life = 1.0f;
			p.maxLife = 1.0f;

			actor->particles.push_back(p);
		}

		// =========================
		// UPDATE PARTICLES
		// =========================
		for (auto& p : actor->particles)
		{
			if (p.life <= 0.0f)
				continue;

			p.pos += p.vel;
			p.life -= ps.decayRate;
		}

		// =========================
		// CLEANUP
		// =========================
		actor->particles.erase(
			std::remove_if(
				actor->particles.begin(),
				actor->particles.end(),
				[](const Modded_Actor::Particle& p)
				{
					return p.life <= 0.0f;
				}
			),
			actor->particles.end()
		);
	}

	
}

void Engine::BackupScene()
{
	scene_backup.clear();

	for (auto& actorPtr : scene_check.actual_actors)
	{
		auto copy = std::make_unique<Modded_Actor>(*actorPtr);
		scene_backup.push_back(std::move(copy));
	}
}

void Engine::RestoreScene()
{
	scene_check.actual_actors.clear();

	for (auto& actorPtr : scene_backup)
	{
		scene_check.actual_actors.push_back(
			std::make_unique<Modded_Actor>(*actorPtr)
		);
	}

	selectedActor = nullptr;

	InitializeScene();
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
		std::string texName = "placeholder";

		if (actor->hasSpriteRenderer)
		{
			texName = actor->sprite.texture;
		}
		else {
			continue;
		}

		SDL_Texture* tex = textureDB[texName];
		if (!tex) continue;

		if (!tex)
		{
			std::cout << "Missing texture: " << texName << std::endl;
		}
		float tex_w, tex_h;
		Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

		if (actor->hasBoxCollider)
		{
			actor->collider.width = tex_w;
			actor->collider.height = tex_h;
		}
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

		float screen_x = actor->sprite.transform.x;
		float screen_y = actor->sprite.transform.y;

		// DEBUG POSITION (put it here)
		std::cout << actor->actor_name
			<< " pos=(" << screen_x << "," << screen_y << ")\n";


		SDL_FRect dst;
		dst.x = screen_x - scaled_pivot_x;
		dst.y = screen_y - scaled_pivot_y;
		dst.w = tex_w;
		dst.h = tex_h;

		ImVec2 mouse = ImGui::GetMousePos();
		bool hovered =
			mouse.x >= dst.x &&
			mouse.x <= dst.x + dst.w &&
			mouse.y >= dst.y &&
			mouse.y <= dst.y + dst.h;

		if (hovered && ImGui::IsMouseClicked(0))
		{
			draggingActor = actor;
			dragging = true;

			dragOffset = {
				mouse.x - actor->sprite.transform.x,
				mouse.y - actor->sprite.transform.y
			};
		}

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

		if (actor->hasParticleSystem)
		{
			for (auto& p : actor->particles)
			{
				if (p.life <= 0) continue;

				SDL_Rect r{
					p.pos.x,
					p.pos.y,
					3, 3
				};

				SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
				SDL_RenderFillRect(renderer, &r);
			}
		}
	}
}


