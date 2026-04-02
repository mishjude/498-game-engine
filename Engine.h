#pragma once
#include <vector>
#include <unordered_map>

#include "glm.hpp"
#include "rapidjson/document.h"
#include "EngineUtils.h"
#include "SceneDB.h"
#include "TemplateDB.h"

class Engine
{
public:
	Engine()
		: template_check("resources/actor_templates/"),
		scene_check(&template_check)
	{
	}
	void GameLoop();
	void Input();
	void Update();
	void Render();
	bool Is_Valid_Move(const glm::ivec2& new_position);
	bool InCameraBounds(int y, int x) const;

private:
	bool running = true;
	bool invalid = false;
	std::string user_input = "";
	glm::ivec2 player_position = glm::ivec2(19, 15);
	int player_health = 3;
	int player_score = 0;
	std::vector<std::vector<char>> actual_curr_map;
	char contact = ' ';
	std::string contact_msg = "";
	std::vector<const Modded_Actor*> alr_score_up;
	EngineUtils engine_check;
	TemplateDB template_check;
	SceneDB scene_check;

	std::vector<const Modded_Actor*> contact_actors;

	enum class InteractionType {
		Nearby,
		Contact
	};

	//improving performance 
	inline uint64_t Pack(int x, int y) const {
		return (static_cast<uint64_t>(x) << 32) | static_cast<uint32_t>(y);
	}

	std::unordered_map<uint64_t, std::vector<Modded_Actor*>> actors_by_position;
};
