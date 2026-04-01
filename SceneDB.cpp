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
            //position and velocity check 
            if (actorData.HasMember("x") && actorData["x"].IsInt() && actorData.HasMember("y") && actorData["y"].IsInt()) {
                actor.position = glm::ivec2(actorData["x"].GetInt(), actorData["y"].GetInt());
                if (actor.actor_name == "player") {
                    modded_player_position = actor.position;
                    player_id = actor.id;
                }
            }

            if (actorData.HasMember("vel_x") && actorData["vel_x"].IsInt()) {
                actor.velocity.x = actorData["vel_x"].GetInt();
            }

            if (actorData.HasMember("vel_y") && actorData["vel_y"].IsInt()) {
                actor.velocity.y = actorData["vel_y"].GetInt();
            }

            if (actorData.HasMember("blocking") && actorData["blocking"].IsBool()) {
                actor.blocking = actorData["blocking"].GetBool();
            }
            if (actorData.HasMember("nearby_dialogue") && actorData["nearby_dialogue"].IsString()) {
                actor.nearby_dialogue = actorData["nearby_dialogue"].GetString();
            }
            if (actorData.HasMember("contact_dialogue") && actorData["contact_dialogue"].IsString()) {
                actor.contact_dialogue = actorData["contact_dialogue"].GetString();
            }

            actors.emplace_back(actor);
        }
    }

    return actors;
}