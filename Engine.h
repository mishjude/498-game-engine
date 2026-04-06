#pragma once
#include <vector>
#include <unordered_map>

#include "glm.hpp"
#include "rapidjson/document.h"
#include "EngineUtils.h"
#include "SceneDB.h"
#include "TemplateDB.h"
#include "ImageDB.h"
#include "SDL_image/SDL_image.h"
#include "SDL_mixer/SDL_mixer.h"
#include "Helper.h"

class Engine
{
public:
	Engine()
		: template_check("resources/actor_templates/"),
		scene_check(&template_check)
	{
	}

	//sdl integration -- change input, update, render to use this later
	bool Init();
	void Run();
	void Shutdown();


	void GameLoop();
	void Update();
	bool Is_Valid_Move(const glm::ivec2& new_position);
	bool InCameraBounds(int y, int x) const;

private:
	//sdl integration -- might need to adapt later 
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	std::vector<SDL_Texture*> intro_textures; // cache for intro images
	size_t current_intro = 0;
	int current_intro_text = 0;

	void LoadIntroImages(); // helper to load intro images
	void ShowIntroScreen();
	void RenderActors();
	void RenderHUD();
	void RenderDialogue();
	void RenderScene();
	void LoadScene(const std::string& scene_to_load);
	bool CheckAABB(
		glm::vec2 posA, float wA, float hA,
		glm::vec2 posB, float wB, float hB,
		glm::vec2 scaleA,
		glm::vec2 scaleB);
	float GetPivotYOffset(Modded_Actor* actor);

	//from hw4
	bool running = true;
	bool invalid = false;
	std::string user_input = "";
	glm::vec2 player_position = glm::vec2(19, 15);
	glm::vec2 camera_pixel_offset = glm::vec2(0, 0);
	int player_health = 3;
	int player_score = 0;
	std::vector<std::vector<char>> actual_curr_map;
	char contact = ' ';
	std::string contact_msg = "";
	std::vector<const Modded_Actor*> alr_score_up;
	EngineUtils engine_check;
	TemplateDB template_check;
	SceneDB scene_check;

	//new
	ImageDB image_check;
	const float CELL_SIZE = 100.0f;
	bool bgm_started = false;
	SDL_Texture* hp_texture = nullptr;
	std::vector<std::string> active_dialogue;
	bool game_over = false;
	std::string game_over_image_path;
	std::string game_over_audio_path;
	glm::vec2 camera_position = glm::vec2(0, 0);;
	glm::vec2 last_input_dir = glm::vec2(0,0);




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
