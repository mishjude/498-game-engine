#ifndef SCENEDB_H
#define SCENEDB_H
#include <string>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <vector>
#include <optional>

#include "rapidjson/filereadstream.h"
#include "rapidjson/document.h"
#include "EngineUtils.h"
#include "glm.hpp"
#include <unordered_set>

namespace fs = std::filesystem;

class TemplateDB;

struct Modded_Actor {
    int id = 0;
    std::string actor_name = "";
    char view = '?';
    glm::vec2 transform_position = glm::vec2(0,0);
    glm::vec2 velocity = glm::vec2(0,0);
    bool blocking = false;
    std::string nearby_dialogue = "";
    std::string contact_dialogue = "";
    std::string template_name = "";

    //needed for rendering
    std::string current_view_image = "";
    std::string view_image = "";
    std::string view_image_back = "";
    std::string view_image_damage = "";
    std::string view_image_attack = "";
    glm::vec2 transform_scale = glm::vec2(1.0f, 1.0f);
    float transform_rotation_degrees = 0.0f;
    glm::ivec2 view_pivot_offset = glm::ivec2(-1, -1);
    bool has_view_pivot_offset_x = false;
    bool has_view_pivot_offset_y = false;
    std::optional<int> render_order;
    bool movement_bounce = false;

    //collisions 
    bool has_box_collider = false;
    float box_collider_width = 0.0f;
    float box_collider_height = 0.0f;
    bool has_box_trigger = false;
    float box_trigger_width = 0.0f;
    float box_trigger_height = 0.0f;
    int damage_sprite_timer = 0;
    int attack_sprite_timer = 0;

    std::unordered_set<Modded_Actor*> colliding_actors_this_frame;

    //audio 
	std::string damage_sfx = "";
	std::string step_sfx = "";
	std::string nearby_sfx = "";
    bool nearby_triggered = false;
};


class SceneDB {

    private: 
        TemplateDB* templateDB;
    
	public:
        std::vector<Modded_Actor> actual_actors;
        std::vector<Modded_Actor*> sorted_actors_by_id;
        glm::vec2 modded_player_position = glm::vec2(0, 0);
        std::string file_path;
        int next_id = 0;
        int player_id = 0;

        SceneDB(TemplateDB* tdb);
		void loadInitialScene();
		void loadScene(const std::string& scene_name);
		std::vector<Modded_Actor> loadActorsFromScene(const std::string& scene_path);
		bool fileExists(const std::string& filename);

};

#endif