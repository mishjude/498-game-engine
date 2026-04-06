#include "SceneDB.h"
#include "TemplateDB.h"
#include <sys/stat.h>

SceneDB::SceneDB(TemplateDB* tdb) : templateDB(tdb) {}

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

        next_id = 0;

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
                actor = *tmpl;
            }

            if (actorData.HasMember("name") && actorData["name"].IsString()) {
                actor.actor_name = actorData["name"].GetString();
            }
            if (actorData.HasMember("view") && actorData["view"].IsString()) {
                actor.view = actorData["view"].GetString()[0];
            }
            //position
            if (actorData.HasMember("transform_position_x") && actorData["transform_position_x"].IsNumber()) {
				actor.transform_position.x = actorData["transform_position_x"].GetFloat();
                if (actor.actor_name == "player") {
                    modded_player_position.x = actor.transform_position.x;
                    player_id = actor.id;
                }
            }

            if (actorData.HasMember("transform_position_y") && actorData["transform_position_y"].IsNumber()) {
                actor.transform_position.y = actorData["transform_position_y"].GetFloat();
                if (actor.actor_name == "player") {
                    modded_player_position.y = actor.transform_position.y;
                    player_id = actor.id;
                }
            }

            if (actorData.HasMember("vel_x") && actorData["vel_x"].IsNumber()) {
                actor.velocity.x = actorData["vel_x"].GetFloat();
            }

            if (actorData.HasMember("vel_y") && actorData["vel_y"].IsNumber()) {
                actor.velocity.y = actorData["vel_y"].GetFloat();
            }

            if (actorData.HasMember("box_collider_width") && actorData["box_collider_width"].IsNumber()) {
                actor.box_collider_width = actorData["box_collider_width"].GetFloat();
            }

            if (actorData.HasMember("box_collider_height") && actorData["box_collider_height"].IsNumber()) {
                actor.box_collider_height =  actorData["box_collider_height"].GetFloat();
			}

            if (actor.box_collider_height > 0.0f && actor.box_collider_width > 0.0f) {
                actor.has_box_collider = true;
			}

            if (actorData.HasMember("box_trigger_width") && actorData["box_trigger_width"].IsNumber()) {
                actor.box_trigger_width = actorData["box_trigger_width"].GetFloat();
            }

            if (actorData.HasMember("box_trigger_height") && actorData["box_trigger_height"].IsNumber()) {
                actor.box_trigger_height = actorData["box_trigger_height"].GetFloat();
            }

            if (actor.box_trigger_height > 0.0f && actor.box_trigger_width > 0.0f) {
                actor.has_box_trigger = true;
            }

            if (actorData.HasMember("nearby_dialogue") && actorData["nearby_dialogue"].IsString()) {
                actor.nearby_dialogue = actorData["nearby_dialogue"].GetString();
            }
            if (actorData.HasMember("contact_dialogue") && actorData["contact_dialogue"].IsString()) {
                actor.contact_dialogue = actorData["contact_dialogue"].GetString();
            }

			//new sdl stuff for rendering
            if (actorData.HasMember("view_image") && actorData["view_image"].IsString()) {
                actor.view_image = actorData["view_image"].GetString();
			}   

            if (actorData.HasMember("view_image_back") && actorData["view_image_back"].IsString()) {
                actor.view_image_back = actorData["view_image_back"].GetString();
            }

            if (actorData.HasMember("view_image_damage") && actorData["view_image_damage"].IsString()) {
                actor.view_image_damage = actorData["view_image_damage"].GetString();
            }
             
            if (actorData.HasMember("view_image_attack") && actorData["view_image_attack"].IsString()) {
                actor.view_image_attack = actorData["view_image_attack"].GetString();
			}

            if (actorData.HasMember("transform_scale_x") && actorData["transform_scale_x"].IsNumber()) {
				actor.transform_scale.x = actorData["transform_scale_x"].GetFloat();
            }

            if(actorData.HasMember("transform_scale_y") && actorData["transform_scale_y"].IsNumber()) {
				actor.transform_scale.y = actorData["transform_scale_y"].GetFloat();
			}

            if (actorData.HasMember("transform_rotation_degrees") && actorData["transform_rotation_degrees"].IsNumber()) {
                actor.transform_rotation_degrees = actorData["transform_rotation_degrees"].GetFloat();
			}

            if (actorData.HasMember("view_pivot_offset_x") && actorData["view_pivot_offset_x"].IsNumber()) {
				actor.has_view_pivot_offset_x = true;
				actor.view_pivot_offset.x = actorData["view_pivot_offset_x"].GetFloat();
            }

			if (actorData.HasMember("view_pivot_offset_y") && actorData["view_pivot_offset_y"].IsNumber()) {
				actor.has_view_pivot_offset_y = true;
                actor.view_pivot_offset.y = actorData["view_pivot_offset_y"].GetFloat();
			}

            if (actorData.HasMember("render_order") && actorData["render_order"].IsInt()) {
                actor.render_order = actorData["render_order"].GetInt();
			}

            if (actorData.HasMember("movement_bounce_enabled") && actorData["movement_bounce_enabled"].IsBool()) {
                actor.movement_bounce = actorData["movement_bounce_enabled"].GetBool();
			}

            if (actorData.HasMember("nearby_dialogue_sfx") && actorData["nearby_dialogue_sfx"].IsString()) {
                actor.nearby_sfx = actorData["nearby_dialogue_sfx"].GetString();
            }

            if (actorData.HasMember("step_sfx") && actorData["step_sfx"].IsString()) {
                actor.step_sfx = actorData["step_sfx"].GetString();
			}

            if (actorData.HasMember("damage_sfx") && actorData["damage_sfx"].IsString()) {
                actor.damage_sfx = actorData["damage_sfx"].GetString();
            }

            actors.emplace_back(actor);
        }
    }

    return actors;
}

