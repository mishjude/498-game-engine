#pragma once
#include "glm.hpp"
#include <vector>
#include "rapidjson/document.h"
#include "EngineUtils.h"

class Engine 
{
public:
	void GameLoop();
	void Input();
	void Update();
	void Render();
	bool Is_Valid_Move(const glm::ivec2& new_position);

private:
	bool running = true;
	bool invalid = false;
	std::string user_input = "";
	glm::ivec2 player_position = glm::ivec2(19, 15);
	int player_health = 3;
	int player_score = 0;
	int cam_width = 13;
	int cam_height = 9;
	std::vector<std::vector<char>> current_map = std::vector<std::vector<char>>(9, std::vector<char>(13, ' '));
	char contact = ' ';
	std::string contact_msg = "";
	std::vector<std::string> alr_score_up;
	EngineUtils engine_check;
};
