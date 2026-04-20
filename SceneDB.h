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
#include <memory>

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

    //ui editor
    struct SpriteRenderer
    {
        std::string texture = "placeholder";
		glm::vec2 transform = { 0.0f, 0.0f };
    };

    SpriteRenderer sprite;
    bool hasSpriteRenderer = false;
   
   
    struct Rigidbody
    {
        float velocityY = 0.0f;
        float gravity = 0.5f;
        bool isKinematic = false;
		bool isGrounded = false;
        float fallStartY = 0.0f;
        bool trackingFall = false;
    };
    Rigidbody rigidbody;
    bool hasRigidBody = false;

    struct ParticleSystem
    {
        int emissionRate = 10;
        float speed = 2.0f;
        float decayRate = 0.016f;
    };

    ParticleSystem particlesys;
    bool hasParticleSystem = false;

    struct Particle
    {
        glm::vec2 pos;
        glm::vec2 vel;
        float life;
        float maxLife;
    };

    std::vector<Particle> particles;

    bool hasScript = false;

    void SetPosition(float x, float y)
    {
        sprite.transform.x = x;
        sprite.transform.y = y;
    }

    float GetX() { return sprite.transform.x; }
    float GetY() { return sprite.transform.y; }

    struct AudioComponent
    {
        std::string clipName;   // what gets dragged in
        float volume = 1.0f;
        bool loop = false;
        bool playOnStart = true;
    };

    bool hasAudio = false;
    AudioComponent audio;

    struct BoxCollider
    {
        bool isTrigger = false;
        bool debugDraw = false;

        float offsetX = 0;
        float offsetY = 0;

        float width = 0;
        float height = 0;
    };

    bool hasBoxCollider = false;
    BoxCollider collider;


    std::unordered_map<std::string, std::shared_ptr<luabridge::LuaRef>> components;
    std::string GetName() { return actor_name; }
    int GetID() { return id; }  
    lua_State* L = nullptr;

    luabridge::LuaRef GetComponentByKey(const std::string& key)
    {
        auto it = components.find(key);
        if (it == components.end())
            return luabridge::LuaRef(L); // nil

        return *(it->second);
    }

    luabridge::LuaRef GetComponent(const std::string& type_name)
    {
        std::vector<std::string> keys;

        for (auto& [key, compPtr] : components)
            keys.push_back(key);

        std::sort(keys.begin(), keys.end());

        for (auto& key : keys)
        {
            auto& comp = *(components[key]);
            luabridge::LuaRef type = comp["type"];

            if (type.isString() && type.cast<std::string>() == type_name)
                return comp;
        }

        return luabridge::LuaRef(L); // nil
    }

    luabridge::LuaRef GetComponents(const std::string& type_name)
    {
        luabridge::LuaRef table = luabridge::newTable(L);

        std::vector<std::string> keys;

        for (auto& [key, compPtr] : components)
            keys.push_back(key);

        std::sort(keys.begin(), keys.end());

        int index = 1;

        for (auto& key : keys)
        {
            auto& comp = *(components[key]);
            luabridge::LuaRef type = comp["type"];

            if (type.isString() && type.cast<std::string>() == type_name)
            {
                table[index++] = comp;
            }
        }

        return table;
    }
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
        std::vector<std::unique_ptr<Modded_Actor>> actual_actors;
        std::vector<Modded_Actor*> sorted_actors_by_id;
        std::string file_path;
        int next_id = 0;

		void loadInitialScene();
		void loadScene(const std::string& scene_name);
        std::vector<std::unique_ptr<Modded_Actor>> loadActorsFromScene(const std::string& scene_path);
		bool fileExists(const std::string& filename);

        SceneDB(TemplateDB* tdb);
        void SetLuaState(lua_State* state);
		void LoadComponentType(lua_State* L, const std::string& type);
		std::vector<PendingStart>pending_starts;

};
#endif