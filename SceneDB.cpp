#include "SceneDB.h"
#include "TemplateDB.h"
#include <sys/stat.h>

SceneDB::SceneDB(TemplateDB* tdb)
    : templateDB(tdb)
{
}
void SceneDB::SetLuaState(lua_State* state)
{
    L = state;
}

void SceneDB::LoadComponentType(lua_State* L, const std::string& type)
{
    std::string path = "resources/component_types/" + type + ".lua";

    if (!std::filesystem::exists(path))
    {
        std::cout << "error: failed to locate component " << type << "\n";
        exit(0);
    }

    luaL_dofile(L, path.c_str());
}

bool SceneDB::fileExists(const std::string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

void SceneDB::loadInitialScene() {
    rapidjson::Document gameDoc;
    EngineUtils::ReadJsonFile("resources/game.config", gameDoc);

    //if initial scene doesn't exist
    if (!gameDoc.HasMember("initial_scene") || !gameDoc["initial_scene"].IsString()) {
        std::cout << "error: initial_scene unspecified";
        exit(0);
    }

    std::string initial_scene = gameDoc["initial_scene"].GetString();

    //checking if it exists
    file_path = "resources/scenes/" + initial_scene + ".scene";
    if (fileExists(file_path)) {
        //"actual" actor vector, load them all in, use this instead of "hardcoded actors"
        actual_actors.clear();
        sorted_actors_by_id.clear();
        next_id = 0; // reset for new scene
        actual_actors = loadActorsFromScene(file_path);
    }
    else {
        std::cout << "error: scene " << initial_scene << " is missing";
        exit(0);
    }
}

void SceneDB::loadScene(const std::string& scene_name) {
    file_path = "resources/scenes/" + scene_name + ".scene";
    if (fileExists(file_path)) {
        actual_actors.clear();
        sorted_actors_by_id.clear();
        next_id = 0; // reset for new scene
        actual_actors = loadActorsFromScene(file_path);
    }
    else {
        std::cout << "error: scene " << scene_name << " is missing";
        exit(0);
    }
}

std::vector<Modded_Actor> SceneDB::loadActorsFromScene(const std::string& scene_path) {
    std::vector<Modded_Actor> actors;
    rapidjson::Document sceneDoc;
    EngineUtils::ReadJsonFile(scene_path, sceneDoc);

    if (sceneDoc.HasMember("actors") && sceneDoc["actors"].IsArray()) {
        const rapidjson::Value& actorArray = sceneDoc["actors"];

        for (rapidjson::SizeType i = 0; i < actorArray.Size(); ++i) {
            const rapidjson::Value& actorData = actorArray[i];

            Modded_Actor actor;
            actor.id = next_id++;

            if (actorData.HasMember("template")) {
                std::string template_name = actorData["template"].GetString();
                std::shared_ptr<Modded_Actor> tmpl = templateDB->GetTemplate(template_name);
                if (!tmpl) {
                    std::cout << "error: template " << template_name << " is missing";
                    exit(0);
                }
                actor.actor_name = tmpl->actor_name;
                actor.template_name = tmpl->template_name;
            }

            if (actorData.HasMember("name") && actorData["name"].IsString()) {
                actor.actor_name = actorData["name"].GetString();
            }

            if (actorData.HasMember("components") && actorData["components"].IsObject())
            {
                const auto& comps = actorData["components"];

                for (auto it = comps.MemberBegin(); it != comps.MemberEnd(); ++it)
                {
                    std::string key = it->name.GetString();
                    std::string type = it->value["type"].GetString();
                    std::string lua_path = "resources/component_types/" + type + ".lua";

                    std::ifstream check(lua_path);
                    if (!check.good())
                    {
                        std::cout << "error: failed to locate component " << type << std::endl;
                        exit(0);
                    }

                    if (luaL_dofile(L, lua_path.c_str()) != 0)
                    {
                        std::cout << "problem with lua file " << type << std::endl;
                        exit(0);
                    }

                    luabridge::LuaRef base = luabridge::getGlobal(L, type.c_str());
                    luabridge::LuaRef instance = luabridge::newTable(L);

                    // REQUIRED by spec
                    instance["key"] = key;

                    ComponentDB::EstablishInheritance(instance, base);

                    actor.components.emplace(
                        key,
                        std::make_shared<luabridge::LuaRef>(instance)
                    );
                }
            }
            actors.emplace_back(actor);
        }
    }

    return actors;
}

