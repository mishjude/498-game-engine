#include "TemplateDB.h"
#include "SceneDB.h"
#include <filesystem>

namespace fs = std::filesystem;

TemplateDB::TemplateDB(const std::string& dir)
    : template_dir(dir)
{
}
void TemplateDB::SetLuaState(lua_State* state)
{
    L = state;
}
void TemplateDB::LoadTemplates() {
    if (!fs::exists(template_dir) || !fs::is_directory(template_dir)) {
        return;
    }

    for (auto& entry : fs::directory_iterator(template_dir)) {
        if (entry.path().extension() == ".template") {

            rapidjson::Document doc;
            EngineUtils::ReadJsonFile(entry.path().string(), doc);

            auto actor = std::make_shared<Modded_Actor>();

            if (doc.HasMember("name") && doc["name"].IsString()) {
                actor->actor_name = doc["name"].GetString();
            }

            if (doc.HasMember("components") && doc["components"].IsObject()) {
                const auto& comps = doc["components"];

                for (auto it = comps.MemberBegin(); it != comps.MemberEnd(); ++it) {

                    std::string key = it->name.GetString();

                    const auto& compData = it->value;

                    if (!compData.HasMember("type") || !compData["type"].IsString()) {
                        std::cout << "error: component missing type\n";
                        exit(0);
                    }

                    std::string type = compData["type"].GetString();
                    std::string lua_path = "resources/component_types/" + type + ".lua";

                    if (!fs::exists(lua_path)) {
                        std::cout << "error: failed to locate component " << type << "\n";
                        exit(0);
                    }

                    if (luaL_dofile(L, lua_path.c_str()) != 0) {
                        std::cout << "problem with lua file " << type << "\n";
                        exit(0);
                    }

                    luabridge::LuaRef base = luabridge::getGlobal(L, type.c_str());
                    luabridge::LuaRef instance = luabridge::newTable(L);

                    instance["key"] = key;
                    instance["type"] = type;

                    ComponentDB::EstablishInheritance(instance, base);

                    for (auto prop = compData.MemberBegin(); prop != compData.MemberEnd(); ++prop) {
                        std::string propName = prop->name.GetString();

                        if (propName == "type") continue;
                        const auto& val = prop->value;

                        if (val.IsString())
                            instance[propName.c_str()] = val.GetString();
                        else if (val.IsInt())
                            instance[propName.c_str()] = val.GetInt();
                        else if (val.IsBool())
                            instance[propName.c_str()] = val.GetBool();
                        else if (val.IsDouble())
                            instance[propName.c_str()] = val.GetDouble();
                    }

                    actor->components.emplace(
                        key,
                        std::make_shared<luabridge::LuaRef>(instance)
                    );
                }
            }

            std::string name = entry.path().stem().string();
            templates[name] = actor;
        }
    }
}

std::shared_ptr<Modded_Actor> TemplateDB::GetTemplate(const std::string& name) const {
    auto it = templates.find(name);
    if (it != templates.end()) return it->second;
    return nullptr;
}
