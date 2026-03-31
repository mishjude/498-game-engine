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
        std::cout << "error: resources/actor_templates/ missing";
        exit(0);
    }

    for (auto& entry : fs::directory_iterator(template_dir)) {
        if (entry.path().extension() == ".template") {
            rapidjson::Document doc;
            EngineUtils::ReadJsonFile(entry.path().string(), doc);

            auto actor = std::make_shared<Modded_Actor>();

            if (doc.HasMember("id")) actor->id = doc["id"].GetInt();
            if (doc.HasMember("view")) actor->view = doc["view"].GetString()[0];
            if (doc.HasMember("blocking")) actor->blocking = doc["blocking"].GetBool();
            if (doc.HasMember("nearby_dialogue")) actor->nearby_dialogue = doc["nearby_dialogue"].GetString();
            if (doc.HasMember("contact_dialogue")) actor->contact_dialogue = doc["contact_dialogue"].GetString();
            if (doc.HasMember("position") && doc["position"].IsArray()) {
                actor->position.x = doc["position"][0].GetInt();
                actor->position.y = doc["position"][1].GetInt();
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
