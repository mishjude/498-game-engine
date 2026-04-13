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
        actual_actors = std::move(loadActorsFromScene(file_path));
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
        actual_actors = std::move(loadActorsFromScene(file_path));
    }
    else {
        std::cout << "error: scene " << scene_name << " is missing";
        exit(0);
    }
}

std::vector<std::unique_ptr<Modded_Actor>> SceneDB::loadActorsFromScene(const std::string& scene_path) {
    std::vector<std::unique_ptr<Modded_Actor>> actors;
    rapidjson::Document sceneDoc;
    EngineUtils::ReadJsonFile(scene_path, sceneDoc);

    if (sceneDoc.HasMember("actors") && sceneDoc["actors"].IsArray()) {
        const rapidjson::Value& actorArray = sceneDoc["actors"];

        for (rapidjson::SizeType i = 0; i < actorArray.Size(); ++i) {
            const rapidjson::Value& actorData = actorArray[i];

            auto actor = std::make_unique<Modded_Actor>();
            actor->id = next_id++;

            if (actorData.HasMember("template")) {
                std::string template_name = actorData["template"].GetString();
                std::shared_ptr<Modded_Actor> tmpl = templateDB->GetTemplate(template_name);
                if (!tmpl) {
                    std::cout << "error: template " << template_name << " is missing";
                    exit(0);
                }
                for (auto& [key, compPtr] : tmpl->components)
                {
                    luabridge::LuaRef instance = luabridge::newTable(L);

                    ComponentDB::EstablishInheritance(instance, *compPtr);

                    actor->components[key] =
                        std::make_shared<luabridge::LuaRef>(instance);

                    instance["actor"] = actor.get();
                    instance["key"] = key;

                }
            }

            if (actorData.HasMember("name") && actorData["name"].IsString()) {
                actor->actor_name = actorData["name"].GetString();
            }

            if (actorData.HasMember("components") && actorData["components"].IsObject())
            {
                const auto& comps = actorData["components"];

                for (auto it = comps.MemberBegin(); it != comps.MemberEnd(); ++it)
                {
                    std::string key = it->name.GetString();
                    const auto& compData = it->value;

                    if (compData.HasMember("type"))
                    {
                        std::string type = compData["type"].GetString();
                        std::string lua_path = "resources/component_types/" + type + ".lua";

                        std::ifstream check(lua_path);
                        if (!check.good())
                        {
                            std::cout << "error: failed to locate component " << type;
                            exit(0);
                        }

                        if (luaL_dofile(L, lua_path.c_str()) != 0)
                        {
                            std::cout << "problem with lua file " << type;
                            exit(0);
                        }

                        luabridge::LuaRef base = luabridge::getGlobal(L, type.c_str());
                        luabridge::LuaRef instance = luabridge::newTable(L);

                        instance["actor"] = actor.get();
                        instance["key"] = key;
                        instance["type"] = type;

                        for (auto prop = compData.MemberBegin(); prop != compData.MemberEnd(); ++prop)
                        {
                            std::string propName = prop->name.GetString();
                            if (propName == "type") continue;

                            if (prop->value.IsString())
                                instance[propName] = prop->value.GetString();
                            else if (prop->value.IsBool())
                                instance[propName] = prop->value.GetBool();
                            else if (prop->value.IsInt())
                                instance[propName] = prop->value.GetInt();
                            else if (prop->value.IsDouble())
                                instance[propName] = prop->value.GetDouble();
                        }

                        ComponentDB::EstablishInheritance(instance, base);

                        actor->components[key] =
                            std::make_shared<luabridge::LuaRef>(instance);
                    }
                    else
                    {
                        auto itExisting = actor->components.find(key);

                        if (itExisting == actor->components.end())
                        {
                            std::cout << "error: overriding non-existent component " << key;
                            exit(0);
                        }

                        luabridge::LuaRef& instance = *itExisting->second;

                        for (auto prop = compData.MemberBegin(); prop != compData.MemberEnd(); ++prop)
                        {
                            std::string propName = prop->name.GetString();

                            if (prop->value.IsString())
                                instance[propName] = prop->value.GetString();
                            else if (prop->value.IsBool())
                                instance[propName] = prop->value.GetBool();
                            else if (prop->value.IsInt())
                                instance[propName] = prop->value.GetInt();
                            else if (prop->value.IsDouble())
                                instance[propName] = prop->value.GetDouble();
                        }
                    }
                }
            }
            actor->L = L;
            actors.emplace_back(std::move(actor));  
        }
    }

    return std::move(actors);
}
