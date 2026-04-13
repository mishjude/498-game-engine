#ifndef SCENEDB_H
#define SCENEDB_H
#include <string>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <vector>
#include <optional>
#include <unordered_set>

#include "rapidjson/filereadstream.h"
#include "rapidjson/document.h"
#include "EngineUtils.h"
#include "glm.hpp"
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include "ComponentDB.h"

namespace fs = std::filesystem;

class TemplateDB;

struct Modded_Actor {
    int id = 0;
    std::string actor_name = "";
    std::string template_name = "";
    std::unordered_map<std::string, std::shared_ptr<luabridge::LuaRef>> components;
};

struct PendingStart {
    Modded_Actor* actor;
    std::string key;
};

class SceneDB {

    private: 
        TemplateDB* templateDB;
        lua_State* L;
    
	public:
        std::vector<Modded_Actor> actual_actors;
        std::vector<Modded_Actor*> sorted_actors_by_id;
        std::string file_path;
        int next_id = 0;

		void loadInitialScene();
		void loadScene(const std::string& scene_name);
		std::vector<Modded_Actor> loadActorsFromScene(const std::string& scene_path);
		bool fileExists(const std::string& filename);

        SceneDB(TemplateDB* tdb);
        void SetLuaState(lua_State* state);
		void LoadComponentType(lua_State* L, const std::string& type);
        std::vector<PendingStart> pending_starts;
		luabridge::LuaRef CreateComponent(const std::string& key, const rapidjson::Value& compData);
};

#endif