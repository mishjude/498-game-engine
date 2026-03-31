#include "TemplateDB.h"
#include "SceneDB.h"
#include <filesystem>

namespace fs = std::filesystem;

TemplateDB::TemplateDB(const std::string& dir)
    : template_dir(dir)
{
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

            if (doc.HasMember("name")) actor->actor_name = doc["name"].GetString();
            if (doc.HasMember("view")) actor->view = doc["view"].GetString()[0];
            if (doc.HasMember("blocking")) actor->blocking = doc["blocking"].GetBool();
            if (doc.HasMember("nearby_dialogue")) actor->nearby_dialogue = doc["nearby_dialogue"].GetString();
            if (doc.HasMember("contact_dialogue")) actor->contact_dialogue = doc["contact_dialogue"].GetString();
            if (doc.HasMember("x") && doc["x"].IsInt() && doc.HasMember("y") && doc["y"].IsInt()) {
                actor->position.x = doc["x"].GetInt();
                actor->position.y = doc["y"].GetInt();
            }

            if (doc.HasMember("vel_x") && doc["vel_x"].IsInt()) {
                actor->velocity.x = doc["vel_x"].GetInt();
            }

            if (doc.HasMember("vel_y") && doc["vel_y"].IsInt()) {
                actor->velocity.y = doc["vel_y"].GetInt();
            }
            std::string name = entry.path().stem().string(); // filename without extension
            templates[name] = actor;
        }
    }
}

std::shared_ptr<Modded_Actor> TemplateDB::GetTemplate(const std::string& name) const {
    auto it = templates.find(name);
    if (it != templates.end()) return it->second;
    return nullptr;
}
