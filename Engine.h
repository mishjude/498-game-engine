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
#include "SceneDB.h"


enum class AssetType
{
	Folder,
	Image,
	Audio,
	Script,
	Unknown
};

struct AssetNode
{
	std::string name;
	std::string fullPath;
	bool isFolder = false;

	AssetType type = AssetType::Unknown;

	AssetNode* parent = nullptr;
	std::vector<std::unique_ptr<AssetNode>> children;

	bool isRenaming = false;
	char renameBuffer[256];
};

struct AssetDragPayload
{
	AssetNode* node;
};

struct Asset
{
	std::string name;
	std::string fullPath;
	std::string relativePath;

	std::string folder;
};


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
	void BuildAssetTreeFromDisk();
	static Modded_Actor* FindActor(const std::string&);
	static luabridge::LuaRef FindAllActors(lua_State* L, const std::string& name);

	//imgui
	void DrawEditorUI();
	void AddScriptToActor(Modded_Actor* actor, const std::string& path);
	SDL_Texture* GetAssetIcon(AssetNode* node);
	void DrawAssetNode(AssetNode* node);
	void MoveNode(AssetNode* dragged, AssetNode* newParent);
	bool IsValidNode(AssetNode* node);
	void DeleteNode(AssetNode* node);
	std::unordered_map<std::string, SDL_Texture*> textureDB;
	std::vector<std::string> textureAssets;
	bool isPlaying = false;
	bool wasPlayingLastFrame = false;

	std::vector<std::unique_ptr<Modded_Actor>> scene_backup;
	void BackupScene();
	void RestoreScene();

	Modded_Actor* renamingActor = nullptr;
	char renameBuffer[256];
	Modded_Actor* actorToDelete = nullptr;
	std::vector<Asset> assetList;
	std::unordered_map<std::string, std::vector<Asset*>> folders;
	std::unique_ptr<AssetNode> assetRoot;
	std::vector<std::function<void()>> deferredOps;
	SDL_FRect GetColliderWorldRect(Modded_Actor* a);

	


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

	Modded_Actor* selectedActor = nullptr;
	bool playing = false;
	bool showAssetBrowser = false;
	std::string pendingTextureKey = "";
	Modded_Actor* draggingActor = nullptr;
	glm::vec2 dragOffset;
	bool dragging = false;
};


