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
            if (doc.HasMember("transform_position_x") && doc["transform_position_x"].IsNumber() && 
                doc.HasMember("transform_position_y") && doc["transform_position_y"].IsNumber()) {
                actor->transform_position.x = doc["x"].GetFloat();
                actor->transform_position.y = doc["y"].GetFloat();
            }

            if (doc.HasMember("vel_x") && doc["vel_x"].IsInt()) {
                actor->velocity.x = doc["vel_x"].GetInt();
            }

            if (doc.HasMember("view_image") && doc["view_image"].IsString()) {
                actor->view_image = doc["view_image"].GetString();
            }

            if (doc.HasMember("transform_position_x") && doc["transform_position_x"].IsNumber() &&
                doc.HasMember("transform_position_y") && doc["transform_position_y"].IsNumber()) {
                actor->transform_scale = glm::ivec2(doc["transform_position_x"].GetFloat(), doc["transform_position_y"].GetFloat());
            }

            if (doc.HasMember("transform_rotation_degrees") && doc["transform_rotation_degrees"].IsNumber()) {
                actor->transform_rotation_degrees = doc["transform_rotation_degrees"].GetFloat();
            }

            if (doc.HasMember("view_pivot_offset_x") && doc["view_pivot_offset_x"].IsNumber()) {
                actor->has_view_pivot_offset_x = true;
                actor->view_pivot_offset.x = doc["view_pivot_offset_x"].GetFloat();
            }

            if (doc.HasMember("view_pivot_offset_y") && doc["view_pivot_offset_y"].IsNumber()) {
                actor->has_view_pivot_offset_y = true;
                actor->view_pivot_offset.y = doc["view_pivot_offset_y"].GetFloat();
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
