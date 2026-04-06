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


            if (doc.HasMember("box_collider_width") && doc["box_collider_width"].IsNumber()) {
                actor->box_collider_width = doc["box_collider_width"].GetFloat();
            }

            if (doc.HasMember("box_collider_height") && doc["box_collider_height"].IsNumber()) {
                actor->box_collider_height = doc["box_collider_height"].GetFloat();
            }

            if (actor->box_collider_height > 0.0f && actor->box_collider_width > 0.0f) {
                actor->has_box_collider = true;
            }

            if (doc.HasMember("box_trigger_width") && doc["box_trigger_width"].IsNumber()) {
                actor->box_trigger_width = doc["box_trigger_width"].GetFloat();
            }

            if (doc.HasMember("box_trigger_height") && doc["box_trigger_height"].IsNumber()) {
                actor->box_trigger_height = doc["box_trigger_height"].GetFloat();
            }

            if (actor->box_trigger_height > 0.0f && actor->box_trigger_width > 0.0f) {
                actor->has_box_trigger = true;
            }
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

            if (doc.HasMember("transform_scale_x") && doc["transform_scale_x"].IsNumber() &&
                doc.HasMember("transform_scale_y") && doc["transform_scale_y"].IsNumber()) {
                actor->transform_scale = glm::ivec2(doc["transform_scale_x"].GetFloat(), doc["transform_scale_y"].GetFloat());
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
