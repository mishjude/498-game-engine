#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include "Engine.h"
#include "MapHeader.h"
#include "EngineUtils.h"
#include "TextDB.h"
#include "AudioDB.h"
#include "AudioHelper.h"

bool Engine::Init() {
	engine_check.checkResourcesDir();
	engine_check.checkGameConfigFile();
	template_check.LoadTemplates();
	scene_check.loadInitialScene();

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
		std::cout << "SDL_Init Error: " << SDL_GetError() << std::endl;
		return false;
	}

	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		std::cout << "IMG_Init Error: " << IMG_GetError() << std::endl;
		return false;
	}

	window = Helper::SDL_CreateWindow(engine_check.actual_game_title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		engine_check.actual_cam_width, engine_check.actual_cam_height, SDL_WINDOW_SHOWN);
	if (!window) {
		std::cout << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
		return false;
	}

	renderer = Helper::SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!renderer) {
		std::cout << "SDL_CreateRenderer Error: " << SDL_GetError() << std::endl;
		return false;
	}

	if (!TextDB::Init(renderer, engine_check.font_name)) {
		return false;
	}

	if (!engine_check.actual_intro_text.empty() && engine_check.font_name.empty()) {
		std::cout << "error: text render failed. No font configured";
		exit(0);
	}
	
	LoadIntroImages(); // load images from engine_check.actual_intro_images (from config)
	GameLoop();

	if (!AudioDB::Init()) {
		return false;
	}

	AudioDB::LoadAndPlayBGM(engine_check.title_music);

	return true;
}

void Engine::LoadIntroImages() {
	for (const std::string& image_name : engine_check.actual_intro_images) {
		std::string path = "resources/images/" + image_name + ".png";

		SDL_Texture* tex = IMG_LoadTexture(renderer, path.c_str());
		if (!tex) {
			std::cout << "error: missing image " << image_name;
			exit(0);
		}

		intro_textures.push_back(tex);
	}
}


void Engine::ShowIntroScreen() {
	SDL_Event e;

	while (Helper::SDL_PollEvent(&e)) {
		if (e.type == SDL_QUIT) {
			running = false;
		}
		else if (e.type == SDL_KEYDOWN) {
			if ((e.key.keysym.scancode == SDL_SCANCODE_SPACE ||
				e.key.keysym.scancode == SDL_SCANCODE_RETURN)) {


				if ((current_intro < intro_textures.size())) {
					current_intro++;
				}

				if (!engine_check.actual_intro_text.empty() &&
					current_intro_text < engine_check.actual_intro_text.size()) {
					current_intro_text++;
				}
				
			}
		}
		else if (e.type == SDL_MOUSEBUTTONDOWN) {
			if (e.button.button == SDL_BUTTON_LEFT) {

				if (current_intro < intro_textures.size()) {
					current_intro++;
				}
				
				if (!engine_check.actual_intro_text.empty() &&
					current_intro_text < engine_check.actual_intro_text.size()) {
					current_intro_text++;
				}
			}
		}
	}

	bool intro_images_done = (current_intro >= intro_textures.size());
	bool intro_text_done = (engine_check.actual_intro_text.empty() ||
		current_intro_text >= engine_check.actual_intro_text.size());


	if (intro_images_done && intro_text_done) {
		AudioDB::StopBGM();
		return;
	}

	SDL_SetRenderDrawColor(renderer,
		engine_check.clear_r,
		engine_check.clear_g,
		engine_check.clear_b,
		255);
	SDL_RenderClear(renderer);

	//draw image if it exists
	if (!intro_textures.empty()) {
		int image_index = current_intro;

		//keep same image if we run out of images but still have text
		if (image_index >= intro_textures.size() && current_intro_text < engine_check.actual_intro_text.size()) {
			image_index = intro_textures.size() - 1;
		}

		//only render if the index is less than the size to prevent segfaults
		if (image_index < intro_textures.size()) {
			Helper::SDL_RenderCopy(renderer, intro_textures[image_index], nullptr, nullptr);
		}
	}

	if (!intro_textures.empty() && !engine_check.actual_intro_text.empty()) {

		int text_index = current_intro_text;
		if (text_index >= engine_check.actual_intro_text.size()) {
			text_index = engine_check.actual_intro_text.size() - 1;
		}

		TextDB::DrawText(
			engine_check.actual_intro_text[text_index],
			25,
			engine_check.actual_cam_height - 50
		);
	}
	TextDB::RenderAll();
	Helper::SDL_RenderPresent(renderer);
}

void Engine::Run() {
	running = true;
	SDL_Event e;

	while (running) {

		bool intro_images_done = (current_intro >= intro_textures.size());
		bool intro_text_done = (engine_check.actual_intro_text.empty() ||
			current_intro_text >= engine_check.actual_intro_text.size());

		if (!intro_images_done || !intro_text_done) {
			ShowIntroScreen();
		}
		else {
			if (!bgm_started && engine_check.gameplay_audio != "") {

				AudioDB::LoadAndPlayBGM(engine_check.gameplay_audio);
				bgm_started = true;
			}
			// Normal clear screen loop (Test 0 behavior)
			while (Helper::SDL_PollEvent(&e)) {
				if (e.type == SDL_QUIT) {
					running = false;
				}
				else if (e.type == SDL_KEYDOWN) {
					bool intro_images_done = (current_intro >= intro_textures.size());
					bool intro_text_done = (engine_check.actual_intro_text.empty() ||
						current_intro_text >= engine_check.actual_intro_text.size());

					if (!intro_images_done || !intro_text_done) {
						continue;
					}

					Input(e.key.keysym.scancode);
				}
			} 

			SDL_SetRenderDrawColor(renderer,
				engine_check.clear_r,
				engine_check.clear_g,
				engine_check.clear_b,
				255);
			SDL_RenderClear(renderer);

			if (!game_over && player_health <= 0) {
				game_over = true;

				if (!engine_check.game_lose_image.empty())
					game_over_image_path = engine_check.game_lose_image;

				if (!engine_check.game_lose_audio.empty()) {
					game_over_audio_path = engine_check.game_lose_audio;
					AudioHelper::Mix_HaltChannel(0); // stop BGM
					AudioDB::LoadAndPlayBGM(engine_check.game_lose_audio);
				}
			}

			if (game_over) {
				SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
				if (game_over_texture) {
					Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
				}
				else {
					exit(0);
				}
				TextDB::RenderAll();
				Helper::SDL_RenderPresent(renderer);
				continue;
			}

			Update();

			float cam_x = player_position.x + engine_check.cam_offset.x;
			float cam_y = player_position.y + engine_check.cam_offset.y;

			camera_pixel_offset.x = cam_x * CELL_SIZE - engine_check.actual_cam_width * 0.5f;
			camera_pixel_offset.y = cam_y * CELL_SIZE - engine_check.actual_cam_height * 0.5f;

			RenderActors();
			RenderHUD();
			RenderDialogue();
			TextDB::RenderAll();

			Helper::SDL_RenderPresent(renderer);
		}
	}

}

void Engine::Shutdown() {
	for (SDL_Texture* tex : intro_textures) {
		SDL_DestroyTexture(tex);
	}
	intro_textures.clear();

	if (renderer) SDL_DestroyRenderer(renderer);
	if (window) SDL_DestroyWindow(window);

	IMG_Quit();
	SDL_Quit();

	AudioDB::Shutdown();
}

void Engine::GameLoop()
{
	//initial rendering
	//engine_check.checkResourcesDir();
	//engine_check.checkGameConfigFile();
	template_check.LoadTemplates();
	scene_check.loadInitialScene();
	

	//print the new start message if it exists
	/*if (engine_check.actual_game_start_message != "") {
		std::cout << engine_check.actual_game_start_message << std::endl;
	}*/


	/*actual_curr_map.clear();
	actual_curr_map.resize(engine_check.actual_cam_height);
	for (int i = 0; i < engine_check.actual_cam_height; ++i) {
		actual_curr_map[i].assign(engine_check.actual_cam_width, ' ');
	}*/

	/*actual_curr_map.assign(
		engine_check.actual_cam_height,
		std::vector<char>(engine_check.actual_cam_width, ' ')
	);*/

	scene_check.sorted_actors_by_id.clear();
	for (Modded_Actor& actor : scene_check.actual_actors) {
		scene_check.sorted_actors_by_id.push_back(&actor);  // Store the address of each actor
		if (actor.view_image != "") {
			image_check.LoadTexture(renderer, actor.view_image);
		}
		if (actor.actor_name == "player") {
			if (engine_check.hp_image == "") {
				std::cout << "error: player actor requires an hp_image be defined";
				exit(0);
			}
		}
	}

	std::sort(scene_check.sorted_actors_by_id.begin(), scene_check.sorted_actors_by_id.end(), [](const Modded_Actor* a, const Modded_Actor* b) {
		return a->id < b->id;
		});

	//spatial lookup map
	actors_by_position.clear();
	for (Modded_Actor& actor : scene_check.actual_actors) {
		actors_by_position[Pack(actor.transform_position.x, actor.transform_position.y)].push_back(&actor);
	}

	player_position = scene_check.modded_player_position;

	

	if (!engine_check.hp_image.empty()) {
		hp_texture = image_check.LoadTexture(renderer, engine_check.hp_image);
	}

	// Camera offset in pixels, centered on player
	//const float CELL_SIZE = 100.0f;
	//camera_pixel_offset.x = player_position.x * CELL_SIZE - engine_check.actual_cam_width * 0.5f;
	//camera_pixel_offset.y = player_position.y * CELL_SIZE - engine_check.actual_cam_height * 0.5f;

	////add in actors
	////if player and actors want to go to same spot, the other actor gets to that spot 
	//for (const Modded_Actor* actor : scene_check.sorted_actors_by_id) {
	//	int actor_x = actor->transform_position.x - cam_pos.x;
	//	int actor_y = actor->transform_position.y - cam_pos.y;
	//	if (actor->id == scene_check.player_id) {
	//		continue;
	//	}
	//	//if actor is in bounds
	//	if (actor->transform_position.x >= cam_pos.x && actor->transform_position.x < cam_pos.x + engine_check.actual_cam_width &&
	//		actor->transform_position.y >= cam_pos.y && actor->transform_position.y < cam_pos.y + engine_check.actual_cam_height) {
	//		if (actor->id != scene_check.player_id) { //making sure other actors are updated first
	//			//actual_curr_map[actor_y][actor_x] = actor->view;
	//			RenderActor(actor, renderer, cam_pos);
	//		}
	//	}
	//}

	////render player last -- def need some sort of if statement here (or earlier) to make sure players cant move to unwalkable spots
	//int player_x = player_position.x - cam_pos.x;
	//int player_y = player_position.y - cam_pos.y;
	//if (player_x >= 0 && player_x < engine_check.actual_cam_width && player_y >= 0 && player_y < engine_check.actual_cam_height) {
	//	//actual_curr_map[player_y][player_x] = 'p';
	//	RenderActor(scene_check.sorted_actors_by_id[scene_check.player_id], renderer, cam_pos);
	//}



	////print map
	//for (int k = 0; k < engine_check.actual_cam_height; k++) {
	//	for (int l = 0; l < engine_check.actual_cam_width; l++) {
	//		std::cout << actual_curr_map[k][l];
	//	}
	//	std::cout << std::endl;
	//}

	////std::cout << initial_render << std::endl;
	//std::cout << "health : " << player_health << ", score : " << player_score << std::endl;
	//std::cout << "Please make a decision..." << std::endl;
	//std::cout << "Your options are \"n\", \"e\", \"s\", \"w\", \"quit\"" << std::endl;



	/*while (running) {

		Input();

		Update();

		actors_by_position.clear();
		for (Modded_Actor& actor : scene_check.actual_actors) {
			actors_by_position[Pack(actor.transform_position.x, actor.transform_position.y)].push_back(&actor);
		}

		if (running) {
			Render();
		}

		invalid = false;
	}*/
}

void Engine::Input(SDL_Scancode key)
{
	Modded_Actor* player = nullptr;

	for (Modded_Actor& actor : scene_check.actual_actors) {
		if (actor.actor_name == "player") {
			player = &actor;
			break;
		}
	}

	if (!player) return;

	glm::ivec2 dir(0, 0);

	switch (key) {
	case SDL_SCANCODE_UP:    dir = { 0, -1 }; break;
	case SDL_SCANCODE_DOWN:  dir = { 0, 1 };  break;
	case SDL_SCANCODE_LEFT:  dir = { -1, 0 }; break;
	case SDL_SCANCODE_RIGHT: dir = { 1, 0 };  break;
	default: return;
	}

	glm::ivec2 new_pos = player->transform_position + dir;

	if (Is_Valid_Move(new_pos)) {
		player->transform_position = new_pos;
		player_position = new_pos;
	}
}

void Engine::Update()
{
	bool triggered_game_over_command = false;
	bool triggered_you_win_command = false;

	// If the player health drops to 0 or "you lose" command occurs
	if (!game_over && (player_health <= 0 || triggered_game_over_command)) {
		game_over = true;

		// Choose bad ending assets if they exist
		if (engine_check.game_lose_image != "") {
			game_over_image_path = engine_check.game_lose_image;
		}

		if (engine_check.game_lose_audio != "") {
			game_over_audio_path = engine_check.game_lose_audio;
			AudioHelper::Mix_HaltChannel(0);// stop bgm
			AudioDB::LoadAndPlayBGM(engine_check.game_lose_audio); // play bad ending audio
		}
		SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
		if (game_over_texture) {
			Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
		}
		else {
			exit(0);
		}
		TextDB::RenderAll();
		Helper::SDL_RenderPresent(renderer);

		return; // skip the rest of Update/Render for this frame
	}

	// If player triggers win command
	if (!game_over && triggered_you_win_command) {
		game_over = true;

		if (engine_check.game_win_image != "") {
			game_over_image_path = engine_check.game_win_image;
		}

		if (engine_check.game_win_audio != "") {
			game_over_audio_path = engine_check.game_win_audio;
			AudioHelper::Mix_HaltChannel(0);                       // stop bgm
			AudioDB::LoadAndPlayBGM(engine_check.game_win_audio);
		}
		SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
		if (game_over_texture) {
			Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
		}
		else {
			exit(0);
		}
		TextDB::RenderAll();
		Helper::SDL_RenderPresent(renderer);

		return; // skip the rest of Update/Render for this frame
	}
	active_dialogue.clear();
	uint64_t actor_frame = Helper::GetFrameNumber();
	bool update_npcs = (actor_frame > 0) && (actor_frame % 60 == 0);

	for (Modded_Actor& actor : scene_check.actual_actors) {
		if (update_npcs) {
			glm::ivec2 new_position = actor.transform_position + actor.velocity;

			if (new_position != actor.transform_position) {
				if (Is_Valid_Move(new_position)) {
					actor.transform_position = new_position;
				}
				else {
					actor.velocity = -actor.velocity; // bounce back
				}
			}
		}
	}

	struct ActorInteraction {
		const Modded_Actor* actor;
		InteractionType type;
	};

	std::vector<ActorInteraction> interactions;

	// ---- SAME interaction detection as before ----
	uint64_t key = Pack(player_position.x, player_position.y);
	auto it = actors_by_position.find(key);

	if (it != actors_by_position.end()) {
		for (const Modded_Actor* actor : it->second) {
			if (actor->actor_name != "player") {
				interactions.push_back({ actor, InteractionType::Contact });
			}
		}
	}

	static const glm::ivec2 offsets[] = {
		{-1,0},{1,0},{0,-1},{0,1},
		{-1,-1},{1,-1},{-1,1},{1,1}
	};

	for (const auto& offset : offsets) {
		glm::ivec2 pos = player_position + offset;
		uint64_t key = Pack(pos.x, pos.y);

		auto it = actors_by_position.find(key);
		if (it != actors_by_position.end()) {
			for (const Modded_Actor* actor : it->second) {
				interactions.push_back({ actor, InteractionType::Nearby });
			}
		}
	}

	// sort by actor id (same as before)
	std::sort(interactions.begin(), interactions.end(),
		[](const ActorInteraction& a, const ActorInteraction& b) {
			return a.actor->id < b.actor->id;
		});

	// ---- cooldown system ----
	static int last_damage_frame = -1000;
	int current_frame = Helper::GetFrameNumber();

	bool next_scene = false;
	std::string scene_to_load;

	for (const ActorInteraction& interaction : interactions) {
		const Modded_Actor* actor = interaction.actor;

		std::string dialogue = (interaction.type == InteractionType::Nearby)
			? actor->nearby_dialogue
			: actor->contact_dialogue;

		if (dialogue.empty()) continue;

		// ---- proceed to (SPECIAL CASE) ----
		if (dialogue.find("proceed to ") != std::string::npos) {
			scene_to_load = EngineUtils::obtain_word_after_phrase(dialogue, "proceed to ");
			next_scene = true;
			break;
		}

		// ---- score up ----
		if (dialogue.find("[score up]") != std::string::npos) {
			bool found = false;
			for (auto* a : alr_score_up) {
				if (a == actor) found = true;
			}
			if (!found) {
				player_score++;
				alr_score_up.push_back(actor);
			}
		}

		// ---- health down (WITH COOLDOWN) ----
		if (dialogue.find("[health down]") != std::string::npos) {
			if (current_frame >= last_damage_frame + 180) {
				player_health--;
				last_damage_frame = current_frame;
				if (player_health <= 0) {
					game_over = true;
					if (engine_check.game_lose_image != "") {
						game_over_image_path = engine_check.game_lose_image;
					}

					if (engine_check.game_lose_audio != "") {
						game_over_audio_path = engine_check.game_lose_audio;
						AudioHelper::Mix_HaltChannel(0);// stop bgm
						AudioDB::LoadAndPlayBGM(engine_check.game_lose_audio); // play bad ending audio
					}
					SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
					if (game_over_texture) {
						Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
					}
					else {
						exit(0);
					}
					TextDB::RenderAll();
					Helper::SDL_RenderPresent(renderer);

					return; // skip the rest of Update/Render for this frame
				}
			}
		}

		// ---- win/lose (ONLY if not in cooldown) ----
		if (current_frame >= last_damage_frame + 180) {
			if (dialogue.find("[you win]") != std::string::npos) {
				game_over = true;

				if (engine_check.game_win_image != "") {
					game_over_image_path = engine_check.game_win_image;
				}

				if (engine_check.game_win_audio != "") {
					game_over_audio_path = engine_check.game_win_audio;
					AudioHelper::Mix_HaltChannel(0);                       // stop bgm
					AudioDB::LoadAndPlayBGM(engine_check.game_win_audio);
				}

				
				SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
				if (game_over_texture) {
					Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
				}
				else {
					exit(0);
				}
				TextDB::RenderAll();
				Helper::SDL_RenderPresent(renderer);

				return;
			}
			if (dialogue.find("[game over]") != std::string::npos) {
				game_over = true;

				// Choose bad ending assets if they exist
				if (engine_check.game_lose_image != "") {
					game_over_image_path = engine_check.game_lose_image;
				}

				if (engine_check.game_lose_audio != "") {
					game_over_audio_path = engine_check.game_lose_audio;
					AudioHelper::Mix_HaltChannel(0);// stop bgm
					AudioDB::LoadAndPlayBGM(engine_check.game_lose_audio); // play bad ending audio
				}
				SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
				if (game_over_texture) {
					Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
				}
				else {
					exit(0);
				}
				TextDB::RenderAll();
				Helper::SDL_RenderPresent(renderer);
				return; // skip the rest of Update/Render for this frame
			}
		}
		active_dialogue.push_back(dialogue);
	}

	if (next_scene) {
		LoadScene(scene_to_load);  // reuse your existing logic
		return;
	}
}

//void Engine::Update()
//{
//	int tiles_wide = engine_check.actual_cam_width / 100;
//	int tiles_high = engine_check.actual_cam_height / 100;
//
//	// Camera position in tiles (centered on player)
//	glm::ivec2 cam_pos = glm::ivec2(
//		player_position.x - tiles_wide / 2,
//		player_position.y - tiles_high / 2
//	);
//
//	////NPC movement	
//	for (Modded_Actor& actor : scene_check.actual_actors) {
//		if (actor.id == scene_check.player_id)
//			continue;
//
//		glm::ivec2 new_position = actor.transform_position + actor.velocity;
//
//		if (new_position != actor.transform_position) {
//			if (Is_Valid_Move(new_position)) {
//				actor.transform_position = new_position;
//			}
//			else {
//				actor.velocity = -actor.velocity;
//			}
//		}
//	}
//
//	glm::ivec2 new_player_position = player_position;
//
//	if (user_input == "quit") {
//		if (engine_check.actual_game_over_bad_message != "") {
//			std::cout << engine_check.actual_game_over_bad_message;
//		}
//		running = false;
//	}
//	else if (user_input == "n") {
//		//width
//		int wall_x = engine_check.actual_cam_width / 2;
//		//height
//		int wall_y = engine_check.actual_cam_height / 2 - 1;
//
//		//NOTE!! hardcoded map is coded to be [height][width], so y then x
//		//current map is the same -> use current map instead to account for actors
//
//		if (InCameraBounds(wall_y, wall_x)) {
//			new_player_position += glm::ivec2(0, -1);
//		}
//	}
//	else if (user_input == "e") {
//		//width
//		int wall_x = engine_check.actual_cam_width / 2 + 1;
//		//height
//		int wall_y = engine_check.actual_cam_height / 2;
//
//		if (InCameraBounds(wall_y, wall_x)) {
//			new_player_position += glm::ivec2(1, 0);
//		}	
//	}
//	else if (user_input == "s") {
//		//width
//		int wall_x = engine_check.actual_cam_width / 2;
//		//height
//		int wall_y = engine_check.actual_cam_height / 2 + 1;
//
//		if (InCameraBounds(wall_y, wall_x)) {
//			new_player_position += glm::ivec2(0, 1);
//		}	
//	}
//	else if (user_input == "w") {
//		//width
//		int wall_x = engine_check.actual_cam_width / 2 - 1;
//		//height
//		int wall_y = engine_check.actual_cam_height / 2;
//
//		if (InCameraBounds(wall_y, wall_x)) {
//			new_player_position += glm::ivec2(-1, 0);
//		}
//	}
//
//	if (Is_Valid_Move(new_player_position)) {
//		player_position = new_player_position;
//	}
//	
//	contact_actors.clear();
//
//	/*for (const Modded_Actor& actor : scene_check.actual_actors) {
//		if (actor.id == scene_check.player_id)
//			continue;
//
//		if (actor.position == player_position) {
//			contact_actors.push_back(&actor);
//		}
//	}*/
//
//	uint64_t key = Pack(player_position.x, player_position.y);
//
//	auto it = actors_by_position.find(key);
//	if (it != actors_by_position.end()) {
//		for (const Modded_Actor* actor : it->second) {
//			if (actor->id != scene_check.player_id) {
//				contact_actors.push_back(actor);
//			}
//		}
//	}
//
//}

//bool Engine::Is_Valid_Move(const glm::ivec2& new_position)
//{
//	for (const Modded_Actor& actor : scene_check.actual_actors) {
//		if (actor.position == new_position && actor.blocking) {
//			return false;
//		}
//	}
//	return true;
//}

bool Engine::Is_Valid_Move(const glm::ivec2& new_position)
{
	uint64_t key = Pack(new_position.x, new_position.y);

	auto it = actors_by_position.find(key);
	if (it == actors_by_position.end()) return true;

	for (const Modded_Actor* actor : it->second) {
		if (actor->blocking) return false;
	}
	return true;
}

bool Engine::InCameraBounds(int y, int x) const {
	return y >= 0 && y < actual_curr_map.size() &&
		x >= 0 && x < actual_curr_map[y].size();
}


void Engine::RenderActors()
{
	std::sort(scene_check.sorted_actors_by_id.begin(),
		scene_check.sorted_actors_by_id.end(),
		[](Modded_Actor* a, Modded_Actor* b)
		{
			int a_val = a->render_order.has_value()
				? static_cast<float>(a->render_order.value())
				: static_cast<float>(a->transform_position.y);

			int b_val = b->render_order.has_value()
				? static_cast<float>(b->render_order.value())
				: static_cast<float>(b->transform_position.y);

			if (a_val != b_val)
				return a_val < b_val;
			return a->id < b->id;
		});
	for (Modded_Actor* actor : scene_check.sorted_actors_by_id)
	{
		if (actor->view_image.empty()) continue;

		SDL_Texture* tex = image_check.GetTexture(actor->view_image);
		if (!tex) continue;

		float tex_w, tex_h;
		Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

		// Determine pivot
		float pivot_x = actor->view_pivot_offset.x >= 0 ? actor->view_pivot_offset.x : tex_w * 0.5f;
		float pivot_y = actor->view_pivot_offset.y >= 0 ? actor->view_pivot_offset.y : tex_h * 0.5f;

		float scaled_pivot_x = pivot_x * glm::abs(actor->transform_scale.x);
		float scaled_pivot_y = pivot_y * glm::abs(actor->transform_scale.y);

		// Compute screen position (pixels)
		float screen_x = actor->transform_position.x * CELL_SIZE - camera_pixel_offset.x;
		float screen_y = actor->transform_position.y * CELL_SIZE - camera_pixel_offset.y;

		SDL_FRect dst;
		dst.x = screen_x - scaled_pivot_x;
		dst.y = screen_y - scaled_pivot_y;
		dst.w = tex_w * glm::abs(actor->transform_scale.x);
		dst.h = tex_h * glm::abs(actor->transform_scale.y);

		SDL_FPoint pivot = { static_cast<int>(pivot_x), static_cast<int>(pivot_y) };

		SDL_RendererFlip flip = SDL_FLIP_NONE;
		if (actor->transform_scale.x < 0) flip = (SDL_RendererFlip)(flip | SDL_FLIP_HORIZONTAL);
		if (actor->transform_scale.y < 0) flip = (SDL_RendererFlip)(flip | SDL_FLIP_VERTICAL);

		Helper::SDL_RenderCopyEx(
			actor->id,
			actor->actor_name,
			renderer,
			tex,
			nullptr,
			&dst,
			actor->transform_rotation_degrees,
			&pivot,
			flip
		);
	}
}

void Engine::RenderHUD()
{
	Modded_Actor* player = nullptr;

	for (Modded_Actor& actor : scene_check.actual_actors) {
		if (actor.actor_name == "player") {
			player = &actor;
			break;
		}
	}

	if (!player) return;

	// ---- Draw HP ----
	if (hp_texture) {
		float w, h;
		Helper::SDL_QueryTexture(hp_texture, &w, &h);

		for (int i = 0; i < player_health; i++) {
			SDL_FRect dst;
			dst.x = 5 + i * (w + 5);
			dst.y = 25;
			dst.w = w;
			dst.h = h;

			Helper::SDL_RenderCopy(renderer, hp_texture, nullptr, &dst);
		}
	}

	// ---- Draw Score ----
	std::string score_text = "score : " + std::to_string(player_score);

	TextDB::DrawText(score_text, 5, 5);
	TextDB::RenderAll();
}

void Engine::RenderDialogue()
{
	int m = active_dialogue.size();
	int height = engine_check.actual_cam_height;

	for (int i = 0; i < m; i++) {
		int y = height - 50 - (m - 1 - i) * 50;

		TextDB::DrawText(
			active_dialogue[i],
			25,
			y
		);
	}
}

void Engine::LoadScene(const std::string& scene_to_load)
{
	// ---- Clear old scene ----
	scene_check.sorted_actors_by_id.clear();
	scene_check.actual_actors.clear();
	actors_by_position.clear();
	active_dialogue.clear();

	alr_score_up.clear();

	// ---- Load new scene ----
	std::string scene_path = "resources/scenes/" + scene_to_load + ".scene";
	if (!scene_check.fileExists(scene_path)) {
		std::cout << "error: scene " << scene_to_load << " is missing";
		exit(0);
	}

	scene_check.loadScene(scene_to_load);

	// ---- Rebuild actor structures ----
	for (Modded_Actor& actor : scene_check.actual_actors) {
		scene_check.sorted_actors_by_id.push_back(&actor);

		actors_by_position[Pack(actor.transform_position.x, actor.transform_position.y)]
			.push_back(&actor);

		if (actor.view_image != "") {
			image_check.LoadTexture(renderer, actor.view_image);
		}
		if (actor.actor_name == "player") {
			if (engine_check.hp_image == "") {
				std::cout << "error: player actor requires an hp_image be defined";
				exit(0);
			}
		}
	}
	// ---- Update player position ----
	player_position = scene_check.modded_player_position;
}

//void Engine::Render()
//{
//
//	int tiles_wide = engine_check.actual_cam_width / 100;
//	int tiles_high = engine_check.actual_cam_height / 100;
//	//centered on player
//	glm::ivec2 cam_pos = glm::ivec2(
//		player_position.x - tiles_wide / 2,
//		player_position.y - tiles_high / 2
//	);
//	/*glm::ivec2 cam_pos = glm::ivec2(
//		player_position.x - (engine_check.actual_cam_width - 1) / 2,
//		player_position.y - (engine_check.actual_cam_height - 1) / 2
//	);*/
//
//	////reset map?
//	//for (auto& row : actual_curr_map) {
//	//	std::fill(row.begin(), row.end(), ' ');
//	//}
//
//
//	struct ActorInteraction {
//		const Modded_Actor* actor;
//		InteractionType type;
//	};
//
//	std::vector<ActorInteraction> interactions;
//	int player_x = player_position.x - cam_pos.x;
//	int player_y = player_position.y - cam_pos.y;
//
//	
//
//	for (const Modded_Actor* actor : scene_check.sorted_actors_by_id) {
//		
//		if (actor->id == scene_check.player_id) {
//			//player will be rendered last
//			//actual_curr_map[player_y][player_x] = 'p';
//			//RenderActor(actor, renderer, cam_pos);
//
//		}
//		//if actor is in bounds
//		if (actor->transform_position.x >= cam_pos.x && actor->transform_position.x < cam_pos.x + tiles_wide &&
//			actor->transform_position.y >= cam_pos.y && actor->transform_position.y < cam_pos.y + tiles_high) {
//			if (actor->id != scene_check.player_id) { //making sure other actors are updated first
//
//				//actual_curr_map[actor_y][actor_x] = actor->view;
//				//RenderActor(actor, renderer, cam_pos);
//			}
//		}
//		
//	}
//
//
//	{
//		uint64_t key = Pack(player_position.x, player_position.y);
//		auto it = actors_by_position.find(key);
//
//		if (it != actors_by_position.end()) {
//			for (const Modded_Actor* actor : it->second) {
//				if (actor->id != scene_check.player_id) {
//					interactions.push_back({ actor, InteractionType::Contact });
//				}
//			}
//		}
//	}
//
//	static const glm::ivec2 offsets[] = {
//		{-1,0},{1,0},{0,-1},{0,1},
//		{-1,-1},{1,-1},{-1,1},{1,1}
//	};
//
//	for (const auto& offset : offsets) {
//		glm::ivec2 pos = player_position + offset;
//		uint64_t key = Pack(pos.x, pos.y);
//
//		auto it = actors_by_position.find(key);
//		if (it != actors_by_position.end()) {
//			for (const Modded_Actor* actor : it->second) {
//				interactions.push_back({ actor, InteractionType::Nearby });
//			}
//		}
//	}
//
//
//	////print map
//	//for (int k = 0; k < actual_curr_map.size(); k++) {
//	//	for (int l = 0; l < actual_curr_map[k].size(); l++) {
//	//		std::cout << actual_curr_map[k][l];
//	//	}
//	//	std::cout << '\n';
//	//}
//
//
//	//checking for substrings
//	std::string score = "[score up]";
//	std::string health = "[health down]";
//	std::string win = "[you win]";
//	std::string lose = "[game over]";
//
//	//if prompting next steps or not
//	bool cont = true;
//	bool won = false;
//	bool lost = false;
//	bool next_scene = false;
//
//	std::string scene_to_load = "";
//
//	//checking for nearby dialogue (in the order they appear)
//	std::sort(interactions.begin(), interactions.end(),
//		[](const ActorInteraction& a, const ActorInteraction& b) {
//			return a.actor->id < b.actor->id;
//		});
//
//	//printing actor dialogue
//	for (const ActorInteraction& interaction : interactions) {
//		const Modded_Actor* actor = interaction.actor;
//		if (interaction.type == InteractionType::Nearby && !actor->nearby_dialogue.empty()) {
//			//std::cout << actor->nearby_dialogue << '\n';
//
//			if (actor->nearby_dialogue.find(score) != std::string::npos ) {
//				bool found = false;
//				for (int j = 0; j < alr_score_up.size(); j++) {
//					if (actor == alr_score_up[j]) {// if it's in there, don't increase score
//						found = true;
//					}
//				}
//
//				if (!found) {
//					player_score++;
//					alr_score_up.push_back(actor);
//				}
//			}
//			if (actor->nearby_dialogue.find(health) != std::string::npos ) {
//				player_health--;
//			}
//
//			//checking if dialogue has proceed to in it 
//			if (actor->nearby_dialogue.find("proceed to ") != std::string::npos) {
//				scene_to_load = EngineUtils::obtain_word_after_phrase(actor->nearby_dialogue, "proceed to ");
//				next_scene = true;
//			}
//		}
//		else if (interaction.type == InteractionType::Contact &&
//			!actor->contact_dialogue.empty()) {
//
//			//std::cout << actor->contact_dialogue << '\n';
//
//			if (actor->contact_dialogue.find(win) != std::string::npos) {
//				cont = false;
//				won = true;
//			}
//			else if (actor->contact_dialogue.find(lose) != std::string::npos) {
//				cont = false;
//				lost = true;
//			}
//			if (actor->contact_dialogue.find(score) != std::string::npos) {
//				bool found = false;
//				for (int j = 0; j < alr_score_up.size(); j++) {
//					if (actor == alr_score_up[j]) {// if it's in there, don't increase score
//						found = true;
//					}
//				}
//
//				if (!found) {
//					player_score++;
//					alr_score_up.push_back(actor);
//				}
//			}
//			if (actor->contact_dialogue.find(health) != std::string::npos) {
//				player_health--;
//			}
//
//			//checking if dialogue has proceed to in it 
//			if (actor->contact_dialogue.find("proceed to ") != std::string::npos) {
//				scene_to_load = EngineUtils::obtain_word_after_phrase(actor->contact_dialogue, "proceed to ");
//				next_scene = true;
//			}
//		}
//	}
//	
//	//reset so it doesnt print every time
//	contact_msg = "";
//	contact = ' ';
//	contact_actors.clear();
//
//	//std::cout << "health : " << player_health << ", score : " << player_score << std::endl;
//
//	//load new scene here if given 
//	if (next_scene) {
//		//clear all actors from the current scene 
//		scene_check.sorted_actors_by_id.clear();
//		scene_check.actual_actors.clear();
//		actors_by_position.clear();
//		actual_curr_map.clear();
//		actual_curr_map.assign(
//			engine_check.actual_cam_height,
//			std::vector<char>(engine_check.actual_cam_width, ' ')
//		);
//
//		alr_score_up.clear(); //clear score up actors so they can be scored up again in the new scene if needed
//
//		//load new scene and actors
//		std::string scene_path = "resources/scenes/" + scene_to_load + ".scene";
//		if (!scene_check.fileExists(scene_path)) {
//			std::cout << "error: scene " << scene_to_load << " is missing";
//			exit(0);
//		}
//		scene_check.loadScene(scene_to_load);
//		
//		for (Modded_Actor& actor : scene_check.actual_actors) {
//			scene_check.sorted_actors_by_id.push_back(&actor);
//
//			actors_by_position[Pack(actor.transform_position.x, actor.transform_position.y)]
//				.push_back(&actor);
//		}
//		std::sort(scene_check.sorted_actors_by_id.begin(), scene_check.sorted_actors_by_id.end(),
//			[](const Modded_Actor* a, const Modded_Actor* b) { return a->id < b->id; });
//
//		player_position = scene_check.modded_player_position;
//
//		//recalculate based on new player position
//		cam_pos = glm::ivec2(
//			player_position.x - (engine_check.actual_cam_width - 1) / 2,
//			player_position.y - (engine_check.actual_cam_height - 1) / 2
//		);
//
//		int player_x = player_position.x - cam_pos.x;
//		int player_y = player_position.y - cam_pos.y;
//
//		//render new scene 
//		for (const Modded_Actor* actor : scene_check.sorted_actors_by_id) {
//			int actor_x = actor->transform_position.x - cam_pos.x;
//			int actor_y = actor->transform_position.y - cam_pos.y;
//			if (actor->id == scene_check.player_id) {
//				//player will be rendered last
//				//actual_curr_map[player_y][player_x] = 'p';
//				//RenderActor(actor, renderer, cam_pos);
//			}
//			//if actor is in bounds
//			if (actor->transform_position.x >= cam_pos.x && actor->transform_position.x < cam_pos.x + engine_check.actual_cam_width &&
//				actor->transform_position.y >= cam_pos.y && actor->transform_position.y < cam_pos.y + engine_check.actual_cam_height) {
//				if (actor->id != scene_check.player_id) { //making sure other actors are updated first
//
//					//actual_curr_map[actor_y][actor_x] = actor->view;
//					//RenderActor(actor, renderer, cam_pos);
//				}
//			}
//		}
//
//		////print new scene
//		//for (int k = 0; k < actual_curr_map.size(); k++) {
//		//	for (int l = 0; l < actual_curr_map[k].size(); l++) {
//		//		std::cout << actual_curr_map[k][l];
//		//	}
//		//	std::cout << '\n';
//		//}
//
//		next_scene = false;
//		//print health again???
//		//std::cout << "health : " << player_health << ", score : " << player_score << std::endl;
//	}
//
//	//prompting next steps
//	/*if (cont && player_health > 0) {
//		std::cout << "Please make a decision..." << std::endl;
//		std::cout << "Your options are \"n\", \"e\", \"s\", \"w\", \"quit\"" << std::endl;
//	}
//	else if (won) {
//		if (engine_check.actual_game_over_good_message != "") {
//			std::cout << engine_check.actual_game_over_good_message;
//		}
//		exit(0);
//	}
//	else if (lost) {
//		if (engine_check.actual_game_over_bad_message != "") {
//			std::cout << engine_check.actual_game_over_bad_message;
//		}
//		exit(0);
//	}
//	else if (player_health <= 0) {
//		if (engine_check.actual_game_over_bad_message != "") {
//			std::cout << engine_check.actual_game_over_bad_message;
//		}
//		exit(0);
//	}*/
//}