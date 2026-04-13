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
           
            /*if (doc.HasMember("transform_position_x") && doc["transform_position_x"].IsNumber() && 
                doc.HasMember("transform_position_y") && doc["transform_position_y"].IsNumber()) {
                actor->transform_position.x = doc["x"].GetFloat();
                actor->transform_position.y = doc["y"].GetFloat();
            }


            if (doc.HasMember("view_image") && doc["view_image"].IsString()) {
                actor->view_image = doc["view_image"].GetString();
            }

            if (doc.HasMember("transform_scale_x") && doc["transform_scale_x"].IsNumber() &&
                doc.HasMember("transform_scale_y") && doc["transform_scale_y"].IsNumber()) {
                actor->transform_scale = glm::vec2(doc["transform_scale_x"].GetFloat(), doc["transform_scale_y"].GetFloat());
            }

            if (doc.HasMember("transform_rotation_degrees") && doc["transform_rotation_degrees"].IsNumber()) {
                actor->transform_rotation_degrees = doc["transform_rotation_degrees"].GetFloat();
            }*/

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
