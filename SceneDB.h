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

namespace fs = std::filesystem;

class TemplateDB;

struct Modded_Actor {
    int id = 0;
    std::string actor_name = "";
    char view = '?';
    glm::ivec2 transform_position = glm::ivec2(0,0);
    glm::ivec2 velocity = glm::ivec2(0,0);
    bool blocking = false;
    std::string nearby_dialogue = "";
    std::string contact_dialogue = "";
    std::string template_name = "";

    //needed for rendering
    std::string view_image = "";
    glm::vec2 transform_scale = glm::vec2(1.0f, 1.0f);
    float transform_rotation_degrees = 0.0f;
    glm::ivec2 view_pivot_offset = glm::ivec2(-1, -1);
    bool has_view_pivot_offset_x = false;
    bool has_view_pivot_offset_y = false;
    int health = 3; //placeholder??? where to find health info....
	int score = 0; //placeholder???
    std::optional<int> render_order;
};


class SceneDB {

    private: 
        TemplateDB* templateDB;
    
	public:
        std::vector<Modded_Actor> actual_actors;
        std::vector<Modded_Actor*> sorted_actors_by_id;
        glm::ivec2 modded_player_position = glm::ivec2(0, 0);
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