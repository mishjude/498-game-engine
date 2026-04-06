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
#include "Input.h"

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
	
	LoadIntroImages(); 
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

	if (!intro_textures.empty()) {
		int image_index = current_intro;
		if (image_index >= intro_textures.size() && current_intro_text < engine_check.actual_intro_text.size()) {
			image_index = intro_textures.size() - 1;
		}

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

	// --- Intro sequence ---
	while (!intro_textures.empty() &&
		(current_intro < intro_textures.size() || current_intro_text < engine_check.actual_intro_text.size())) {
		while (Helper::SDL_PollEvent(&e)) {
			if (e.type == SDL_QUIT) running = false;
			Input::ProcessEvent(e);
		}

		ShowIntroScreen();
		Input::LateUpdate(); // finalize key states for intro
	}

	// BGM start
	if (!bgm_started && engine_check.gameplay_audio != "") {
		AudioDB::LoadAndPlayBGM(engine_check.gameplay_audio);
		bgm_started = true;
	}

	// --- First frame update BEFORE rendering frame 0 ---
	while (Helper::SDL_PollEvent(&e)) {
		if (e.type == SDL_QUIT) running = false;
		Input::ProcessEvent(e);
	}

	Update();            // move player + NPCs before first render
	Input::LateUpdate(); // finalize input states

	// --- Render first frame ---
	SDL_SetRenderDrawColor(renderer,
		engine_check.clear_r,
		engine_check.clear_g,
		engine_check.clear_b,
		255);
	SDL_RenderClear(renderer);

	// Initialize camera_position so easing starts correctly
	camera_position = player_position + engine_check.cam_offset;

	// Then convert to pixel offset for rendering
	float zoom = engine_check.zoom_factor;
	camera_pixel_offset.x = camera_position.x * CELL_SIZE - (engine_check.actual_cam_width * 0.5f) / zoom;
	camera_pixel_offset.y = camera_position.y * CELL_SIZE - (engine_check.actual_cam_height * 0.5f) / zoom;

	SDL_RenderSetScale(renderer, engine_check.zoom_factor, engine_check.zoom_factor);
	RenderActors();
	SDL_RenderSetScale(renderer, 1.0f, 1.0f);
	RenderHUD();
	RenderDialogue();
	TextDB::RenderAll();
	Helper::SDL_RenderPresent(renderer);

	// --- Main game loop ---
	while (running) {

		// Poll events
		while (Helper::SDL_PollEvent(&e)) {
			if (e.type == SDL_QUIT) running = false;
			Input::ProcessEvent(e);
		}

		// Clear screen
		SDL_SetRenderDrawColor(renderer,
			engine_check.clear_r,
			engine_check.clear_g,
			engine_check.clear_b,
			255);
		SDL_RenderClear(renderer);

		// Update actors and input
		Update();
		Input::LateUpdate();

		if (!game_over) {

			SDL_RenderSetScale(renderer, engine_check.zoom_factor, engine_check.zoom_factor);
			RenderActors();
			SDL_RenderSetScale(renderer, 1.0f, 1.0f);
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
	template_check.LoadTemplates();
	scene_check.loadInitialScene();

	scene_check.sorted_actors_by_id.clear();
	for (Modded_Actor& actor : scene_check.actual_actors) {
		scene_check.sorted_actors_by_id.push_back(&actor);
		if (actor.view_image != "") {
			image_check.LoadTexture(renderer, actor.view_image);
			actor.current_view_image = actor.view_image;
		}
		if (actor.view_image_back != "") {
			image_check.LoadTexture(renderer, actor.view_image_back);
		}
		if (actor.view_image_damage != "") {
			image_check.LoadTexture(renderer, actor.view_image_damage);
		}
		if (actor.view_image_attack != "") {
			image_check.LoadTexture(renderer, actor.view_image_attack);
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

}

//void Engine::Update()
//{
//	if (game_over) {
//		return;
//	}
//
//	active_dialogue.clear();
//	uint64_t actor_frame = Helper::GetFrameNumber();
//
//	//continuous player movement
//	glm::vec2 dir(0.0f);
//	if (Input::GetKey(SDL_SCANCODE_W) || Input::GetKey(SDL_SCANCODE_UP))    dir.y -= 1.0f;
//	if (Input::GetKey(SDL_SCANCODE_S) || Input::GetKey(SDL_SCANCODE_DOWN))  dir.y += 1.0f;
//	if (Input::GetKey(SDL_SCANCODE_A) || Input::GetKey(SDL_SCANCODE_LEFT))  dir.x -= 1.0f;
//	if (Input::GetKey(SDL_SCANCODE_D) || Input::GetKey(SDL_SCANCODE_RIGHT)) dir.x += 1.0f;
//
//	if (dir.x != 0.0f || dir.y != 0.0f) {
//		dir = glm::normalize(dir);
//		float player_movement_speed = engine_check.player_movement_speed;
//		glm::vec2 new_pos = player_position + dir * player_movement_speed;
//
//		if (Is_Valid_Move(new_pos)) {
//			player_position = new_pos;
//			for (Modded_Actor& actor : scene_check.actual_actors) {
//				if (actor.actor_name == "player") {
//					actor.transform_position = new_pos;
//					if (engine_check.x_scale_actor_flipping_on_movement) {
//						if (dir.x > 0.0f) {
//							actor.transform_scale.x = glm::abs(actor.transform_scale.x);
//						}
//						else if (dir.x < 0.0f) {
//							actor.transform_scale.x = -glm::abs(actor.transform_scale.x);
//						}
//					}
//					if (!actor.view_image_back.empty()) {
//
//						if (dir.y < 0.0f) {
//							actor.current_view_image = actor.view_image_back;
//						}
//						else if (dir.y > 0.0f) {
//							actor.current_view_image = actor.view_image;
//						}
//					}
//					last_input_dir = dir;
//					break;
//				}
//			}
//		}
//	}
//	else {
//		// If no movement keys are pressed, reset last_input_dir to zero
//		last_input_dir = glm::vec2(0.0f);
//	}
//
//	for (Modded_Actor& actor : scene_check.actual_actors) {
//		if (actor.actor_name == "player") continue;
//		
//		glm::vec2 new_position = actor.transform_position + actor.velocity;
//		if (new_position != actor.transform_position) {
//			if (Is_Valid_Move(new_position)) {
//				actor.transform_position = new_position;
//			}
//			else {
//				actor.velocity = -actor.velocity;
//			}
//
//			if (engine_check.x_scale_actor_flipping_on_movement) {
//				if (actor.velocity.x > 0.0f) {
//					actor.transform_scale.x = glm::abs(actor.transform_scale.x);
//				}
//				else if (actor.velocity.x < 0.0f) {
//					actor.transform_scale.x = -glm::abs(actor.transform_scale.x);
//				}
//			}
//			if (!actor.view_image_back.empty()) {
//
//				if (actor.velocity.y < 0.0f) {
//					actor.current_view_image = actor.view_image_back;
//				}
//				else if (actor.velocity.y > 0.0f) {
//					actor.current_view_image = actor.view_image;
//				}
//				// Do nothing if velocity.y == 0
//			}
//		}
//		
//	}
//
//	// --- Rebuild spatial lookup map AFTER movement ---
//	actors_by_position.clear();
//	for (Modded_Actor& actor : scene_check.actual_actors) {
//		actors_by_position[Pack(actor.transform_position.x, actor.transform_position.y)].push_back(&actor);
//	}
//
//	struct ActorInteraction {
//		const Modded_Actor* actor;
//		InteractionType type;
//	};
//
//	std::vector<ActorInteraction> interactions;
//
//	uint64_t key = Pack(player_position.x, player_position.y);
//	auto it = actors_by_position.find(key);
//
//	if (it != actors_by_position.end()) {
//		for (const Modded_Actor* actor : it->second) {
//			if (actor->actor_name != "player") {
//				interactions.push_back({ actor, InteractionType::Contact });
//			}
//		}
//	}
//
//	static const glm::vec2 offsets[] = {
//		{-1,0},{1,0},{0,-1},{0,1},
//		{-1,-1},{1,-1},{-1,1},{1,1}
//	};
//
//	for (const auto& offset : offsets) {
//		glm::vec2 pos = player_position + offset;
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
//	std::sort(interactions.begin(), interactions.end(),
//		[](const ActorInteraction& a, const ActorInteraction& b) {
//			return a.actor->id < b.actor->id;
//		});
//
//	static int last_damage_frame = -1000;
//	int current_frame = Helper::GetFrameNumber();
//	bool next_scene = false;
//	std::string scene_to_load;
//
//	for (const ActorInteraction& interaction : interactions) {
//		const Modded_Actor* actor = interaction.actor;
//
//		std::string dialogue = (interaction.type == InteractionType::Nearby)
//			? actor->nearby_dialogue
//			: actor->contact_dialogue;
//
//		if (dialogue.empty()) continue;
//
//		if (dialogue.find("proceed to ") != std::string::npos) {
//			scene_to_load = EngineUtils::obtain_word_after_phrase(dialogue, "proceed to ");
//			next_scene = true;
//			break;
//		}
//
//		if (dialogue.find("[score up]") != std::string::npos) {
//			if (std::find(alr_score_up.begin(), alr_score_up.end(), actor) == alr_score_up.end()) {
//                player_score++;
//                alr_score_up.push_back(actor);
//            }
//		}
//
//		if (dialogue.find("[health down]") != std::string::npos) {
//			if (current_frame >= last_damage_frame + 180) {
//				player_health--;
//				last_damage_frame = current_frame;
//				if (player_health <= 0) {
//					game_over = true;
//					if (engine_check.game_lose_image != "") {
//						game_over_image_path = engine_check.game_lose_image;
//					}
//
//					if (engine_check.game_lose_audio != "") {
//						game_over_audio_path = engine_check.game_lose_audio;
//						AudioHelper::Mix_HaltChannel(0);
//						AudioDB::LoadAndPlayClip(engine_check.game_lose_audio);
//					}
//					SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
//					if (game_over_texture) {
//						Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
//					}
//					else {
//						exit(0);
//					}
//					TextDB::RenderAll();
//					Helper::SDL_RenderPresent(renderer);
//
//					return;
//				}
//			}
//		}
//		if (current_frame >= last_damage_frame + 180) {
//			if (dialogue.find("[you win]") != std::string::npos) {
//				game_over = true;
//
//				if (engine_check.game_win_image != "") {
//					game_over_image_path = engine_check.game_win_image;
//				}
//
//				if (engine_check.game_win_audio != "") {
//					game_over_audio_path = engine_check.game_win_audio;
//					AudioHelper::Mix_HaltChannel(0);
//					AudioDB::LoadAndPlayClip(engine_check.game_win_audio);
//				}
//
//				
//				SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
//				if (game_over_texture) {
//					Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
//				}
//				else {
//					exit(0);
//				}
//				TextDB::RenderAll();
//				Helper::SDL_RenderPresent(renderer);
//				return;
//			}
//			if (dialogue.find("[game over]") != std::string::npos) {
//				game_over = true;
//
//				if (engine_check.game_lose_image != "") {
//					game_over_image_path = engine_check.game_lose_image;
//				}
//
//				if (engine_check.game_lose_audio != "") {
//					game_over_audio_path = engine_check.game_lose_audio;
//					AudioHelper::Mix_HaltChannel(0);
//					AudioDB::LoadAndPlayBGM(engine_check.game_lose_audio);
//				}
//				SDL_Texture* game_over_texture = image_check.LoadTexture(renderer, game_over_image_path);
//				if (game_over_texture) {
//					Helper::SDL_RenderCopy(renderer, game_over_texture, nullptr, nullptr);
//				}
//				else {
//					exit(0);
//				}
//				TextDB::RenderAll();
//				Helper::SDL_RenderPresent(renderer);
//				return;
//			}
//		}
//		active_dialogue.push_back(dialogue);
//	}
//
//	if (next_scene) {
//		LoadScene(scene_to_load);
//		return;
//	}
//
//	glm::vec2 target_cam = player_position + engine_check.cam_offset;
//	camera_position = glm::mix(camera_position, target_cam, engine_check.cam_ease_factor);
//	camera_pixel_offset.x = camera_position.x * CELL_SIZE - (engine_check.actual_cam_width * 0.5f) / engine_check.zoom_factor;
//	camera_pixel_offset.y = camera_position.y * CELL_SIZE - (engine_check.actual_cam_height * 0.5f) / engine_check.zoom_factor;
//}

void Engine::Update()
{
	if (game_over) return;

	active_dialogue.clear();

	// --- Get player input ---
	glm::vec2 dir(0.0f);
	if (Input::GetKey(SDL_SCANCODE_W) || Input::GetKey(SDL_SCANCODE_UP))    dir.y -= 1.0f;
	if (Input::GetKey(SDL_SCANCODE_S) || Input::GetKey(SDL_SCANCODE_DOWN))  dir.y += 1.0f;
	if (Input::GetKey(SDL_SCANCODE_A) || Input::GetKey(SDL_SCANCODE_LEFT))  dir.x -= 1.0f;
	if (Input::GetKey(SDL_SCANCODE_D) || Input::GetKey(SDL_SCANCODE_RIGHT)) dir.x += 1.0f;

	if (dir.x != 0.0f || dir.y != 0.0f)
		dir = glm::normalize(dir);

	last_input_dir = dir;
	
	// --- Clear collision sets ---
	for (Modded_Actor& actor : scene_check.actual_actors) {
		actor.colliding_actors_this_frame.clear();
	}

	// --- Update all actors ---
	for (Modded_Actor& actor : scene_check.actual_actors)
	{
		glm::vec2 desired_pos = actor.transform_position;

		// --- PLAYER ---
		if (actor.actor_name == "player")
		{
			float speed = engine_check.player_movement_speed;
			desired_pos = actor.transform_position + dir * speed;

			// flip
			if (engine_check.x_scale_actor_flipping_on_movement) {
				if (dir.x > 0.0f) actor.transform_scale.x = glm::abs(actor.transform_scale.x);
				else if (dir.x < 0.0f) actor.transform_scale.x = -glm::abs(actor.transform_scale.x);
			}

			// back image
			if (!actor.view_image_back.empty()) {
				if (dir.y < 0.0f) actor.current_view_image = actor.view_image_back;
				else if (dir.y > 0.0f) actor.current_view_image = actor.view_image;
			}
		}
		// --- NPC ---
		else
		{
			desired_pos = actor.transform_position + actor.velocity;

			if (engine_check.x_scale_actor_flipping_on_movement) {
				if (actor.velocity.x > 0.0f) actor.transform_scale.x = glm::abs(actor.transform_scale.x);
				else if (actor.velocity.x < 0.0f) actor.transform_scale.x = -glm::abs(actor.transform_scale.x);
			}

			if (!actor.view_image_back.empty()) {
				if (actor.velocity.y < 0.0f) actor.current_view_image = actor.view_image_back;
				else if (actor.velocity.y > 0.0f) actor.current_view_image = actor.view_image;
			}
		}

		// --- COLLISION CHECK ---
		if (actor.has_box_collider)
		{
			for (Modded_Actor& other : scene_check.actual_actors)
			{
				if (&actor == &other) continue;
				if (!other.has_box_collider) continue;

				// AABB
				float halfA_w = (actor.box_collider_width * glm::abs(actor.transform_scale.x)) * 0.5f;
				float halfA_h = (actor.box_collider_height * glm::abs(actor.transform_scale.y)) * 0.5f;

				float halfB_w = (other.box_collider_width * glm::abs(other.transform_scale.x)) * 0.5f;
				float halfB_h = (other.box_collider_height * glm::abs(other.transform_scale.y)) * 0.5f;

				float leftA = desired_pos.x - halfA_w;
				float rightA = desired_pos.x + halfA_w;
				float topA = desired_pos.y - halfA_h;
				float bottomA = desired_pos.y + halfA_h;

				float leftB = other.transform_position.x - halfB_w;
				float rightB = other.transform_position.x + halfB_w;
				float topB = other.transform_position.y - halfB_h;
				float bottomB = other.transform_position.y + halfB_h;

				bool overlap = (leftA < rightB &&
					rightA > leftB &&
					topA < bottomB &&
					bottomA > topB);

				if (overlap)
				{
					actor.colliding_actors_this_frame.insert(&other);
					other.colliding_actors_this_frame.insert(&actor);
				}
			}
		}

		// --- RESOLVE MOVEMENT ---
		if (!actor.colliding_actors_this_frame.empty())
		{
			if (actor.actor_name != "player") {
				actor.velocity = -actor.velocity;
			}
		}
		else
		{
			actor.transform_position = desired_pos;

			if (actor.actor_name == "player") {
				player_position = desired_pos;
			}
		}

		// --- HANDLE TEMP SPRITES ---
		if (actor.damage_sprite_timer > 0) {
			actor.damage_sprite_timer--;

			if (actor.damage_sprite_timer == 0) {
				actor.current_view_image = actor.view_image; // revert
			}
		}

		if (actor.attack_sprite_timer > 0) {
			actor.attack_sprite_timer--;

			if (actor.attack_sprite_timer == 0) {
				actor.current_view_image = actor.view_image; // revert
			}
		}
	}

	// --- FIND PLAYER ---
	Modded_Actor* player_actor = nullptr;
	for (Modded_Actor& actor : scene_check.actual_actors) {
		if (actor.actor_name == "player") {
			player_actor = &actor;
			break;
		}
	}

	if ((last_input_dir.x != 0.0f || last_input_dir.y != 0.0f) &&
		Helper::GetFrameNumber() % 20 == 0) {
		if (!player_actor->step_sfx.empty()) {
			int ch = (Helper::GetFrameNumber() % 48) + 2;
			AudioDB::LoadAndPlaySFX(player_actor->step_sfx, ch);
		}
	}

	// --- CONTACT DIALOGUE (collisions) ---
	static int last_damage_frame = -1000;
	int current_frame = Helper::GetFrameNumber();

	for (Modded_Actor* other : player_actor->colliding_actors_this_frame)
	{
		std::string dialogue = other->contact_dialogue;
		if (dialogue.empty()) continue;

		if (dialogue.find("[score up]") != std::string::npos) {
			player_score++;
			if (!engine_check.score_sfx.empty()) {
				AudioDB::LoadAndPlaySFX(engine_check.score_sfx, 1);
			}
		}

		if (dialogue.find("[health down]") != std::string::npos) {
			if (current_frame >= last_damage_frame + 180) {
				player_health--;
				if (player_actor->view_image_damage != "") {
					player_actor->current_view_image = player_actor->view_image_damage;
					player_actor->damage_sprite_timer = 30;
				}

				if (other->view_image_attack != "") {
					other->current_view_image = other->view_image_attack;
					other->attack_sprite_timer = 30;
				}
				if (!player_actor->damage_sfx.empty()) {
					int ch = (current_frame % 48) + 2;
					AudioDB::LoadAndPlaySFX(player_actor->damage_sfx, ch);
				}
				last_damage_frame = current_frame;
			}
		}

	}



	// --- TRIGGER DIALOGUE (nearby) ---
	for (Modded_Actor& actor : scene_check.actual_actors)
	{
		if (&actor == player_actor) continue;
		if (!actor.has_box_trigger || !player_actor->has_box_trigger) continue;

		// AABB trigger
		float halfA_w = (player_actor->box_trigger_width * glm::abs(player_actor->transform_scale.x)) * 0.5f;
		float halfA_h = (player_actor->box_trigger_height * glm::abs(player_actor->transform_scale.y)) * 0.5f;

		float halfB_w = (actor.box_trigger_width * glm::abs(actor.transform_scale.x)) * 0.5f;
		float halfB_h = (actor.box_trigger_height * glm::abs(actor.transform_scale.y)) * 0.5f;

		float leftA = player_actor->transform_position.x - halfA_w;
		float rightA = player_actor->transform_position.x + halfA_w;
		float topA = player_actor->transform_position.y - halfA_h;
		float bottomA = player_actor->transform_position.y + halfA_h;

		float leftB = actor.transform_position.x - halfB_w;
		float rightB = actor.transform_position.x + halfB_w;
		float topB = actor.transform_position.y - halfB_h;
		float bottomB = actor.transform_position.y + halfB_h;

		bool overlap = (leftA < rightB &&
			rightA > leftB &&
			topA < bottomB &&
			bottomA > topB);

		if (overlap && !actor.nearby_dialogue.empty()) {

			if (!actor.nearby_triggered) { // <-- play SFX only once per trigger
				if (actor.nearby_dialogue.find("[score up]") != std::string::npos) {
					player_score += 1;
					AudioDB::LoadAndPlaySFX(engine_check.score_sfx, 1);
				}
				else if (actor.nearby_dialogue.find("[health down]") != std::string::npos) {
					player_health -= 1;
					AudioDB::LoadAndPlaySFX(player_actor->damage_sfx, (Helper::GetFrameNumber() % 48) + 2);
				}
				else {
					//active_dialogue.push_back(actor.nearby_dialogue);
					AudioDB::LoadAndPlaySFX(actor.nearby_sfx, (Helper::GetFrameNumber() % 48) + 2);
				}

				actor.nearby_triggered = true; // mark it as triggered
			}
			active_dialogue.push_back(actor.nearby_dialogue);
		}
		else {
			// reset the trigger when player moves away
			actor.nearby_triggered = false;
		}
	}

	// --- CAMERA ---
	glm::vec2 target_cam = player_position + engine_check.cam_offset;
	camera_position = glm::mix(camera_position, target_cam, engine_check.cam_ease_factor);

	camera_pixel_offset.x = camera_position.x * CELL_SIZE - (engine_check.actual_cam_width * 0.5f) / engine_check.zoom_factor;
	camera_pixel_offset.y = camera_position.y * CELL_SIZE - (engine_check.actual_cam_height * 0.5f) / engine_check.zoom_factor;
}

bool Engine::CheckAABB(
	glm::vec2 posA, float wA, float hA,
	glm::vec2 posB, float wB, float hB,
	glm::vec2 scaleA,
	glm::vec2 scaleB)
{
	float halfA_w = (wA * glm::abs(scaleA.x)) * 0.5f;
	float halfA_h = (hA * glm::abs(scaleA.y)) * 0.5f;

	float halfB_w = (wB * glm::abs(scaleB.x)) * 0.5f;
	float halfB_h = (hB * glm::abs(scaleB.y)) * 0.5f;

	float leftA = posA.x - halfA_w;
	float rightA = posA.x + halfA_w;
	float topA = posA.y - halfA_h;
	float bottomA = posA.y + halfA_h;

	float leftB = posB.x - halfB_w;
	float rightB = posB.x + halfB_w;
	float topB = posB.y - halfB_h;
	float bottomB = posB.y + halfB_h;

	return (leftA < rightB &&
		rightA > leftB &&
		topA < bottomB &&
		bottomA > topB);
}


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

float Engine::GetPivotYOffset(Modded_Actor* actor)
{
	SDL_Texture* tex = image_check.GetTexture(actor->current_view_image);
	if (!tex) return 0.0f;

	float tex_w, tex_h;
	Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

	float pivot_y = actor->view_pivot_offset.y >= 0
		? actor->view_pivot_offset.y
		: tex_h * 0.5f;

	return pivot_y / CELL_SIZE; // convert pixels ? world units
}


void Engine::RenderActors()
{
	std::sort(scene_check.sorted_actors_by_id.begin(),
		scene_check.sorted_actors_by_id.end(),
		[&](Modded_Actor* a, Modded_Actor* b)
		{
			// 1. render_order priority
			if (a->render_order.has_value() && b->render_order.has_value()) {
				if (a->render_order.value() != b->render_order.value())
					return a->render_order.value() < b->render_order.value();
			}
			else if (a->render_order.has_value()) return true;
			else if (b->render_order.has_value()) return false;

			// 2. DEPTH = "feet position"
			float a_depth = a->transform_position.y + GetPivotYOffset(a);
			float b_depth = b->transform_position.y + GetPivotYOffset(b);

			if (a_depth != b_depth)
				return a_depth < b_depth;

			// 3. tie-break
			return a->id < b->id;
		});

	uint64_t current_frame = Helper::GetFrameNumber();
	for (Modded_Actor* actor : scene_check.sorted_actors_by_id)
	{
		if (actor->current_view_image.empty()) continue;

		SDL_Texture* tex = image_check.GetTexture(actor->current_view_image);
		if (!tex) continue;
		float tex_w, tex_h;
		Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

		float pivot_x = actor->view_pivot_offset.x >= 0 ? actor->view_pivot_offset.x : tex_w * 0.5f;
		float pivot_y = actor->view_pivot_offset.y >= 0 ? actor->view_pivot_offset.y : tex_h * 0.5f;
		float scaled_pivot_x = pivot_x * glm::abs(actor->transform_scale.x);
		float scaled_pivot_y = pivot_y * glm::abs(actor->transform_scale.y);

		float screen_x = actor->transform_position.x * CELL_SIZE - camera_pixel_offset.x;
		float screen_y = actor->transform_position.y * CELL_SIZE - camera_pixel_offset.y;

		if (actor->movement_bounce)
		{
			bool is_moving = false;

			if (actor->actor_name == "player") {
				is_moving = (last_input_dir.x != 0.0f || last_input_dir.y != 0.0f);
			}
			else {
				is_moving = (actor->velocity.x != 0.0f || actor->velocity.y != 0.0f);
			}

			if (is_moving) {
				float bounce_y = -glm::abs(glm::sin(current_frame * 0.15f)) * 10.0f;
				screen_y += bounce_y;
			}
		}

		SDL_FRect dst;
		dst.x = screen_x - scaled_pivot_x;
		dst.y = screen_y - scaled_pivot_y;
		dst.w = tex_w * glm::abs(actor->transform_scale.x);
		dst.h = tex_h * glm::abs(actor->transform_scale.y);

		SDL_FPoint pivot = {pivot_x, pivot_y};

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
	scene_check.sorted_actors_by_id.clear();
	scene_check.actual_actors.clear();
	actors_by_position.clear();
	active_dialogue.clear();

	alr_score_up.clear();

	std::string scene_path = "resources/scenes/" + scene_to_load + ".scene";
	if (!scene_check.fileExists(scene_path)) {
		std::cout << "error: scene " << scene_to_load << " is missing";
		exit(0);
	}

	scene_check.loadScene(scene_to_load);
	for (Modded_Actor& actor : scene_check.actual_actors) {
		scene_check.sorted_actors_by_id.push_back(&actor);

		actors_by_position[Pack(actor.transform_position.x, actor.transform_position.y)]
			.push_back(&actor);

		if (actor.view_image != "") {
			image_check.LoadTexture(renderer, actor.view_image);
		}
		if (actor.view_image_back != "") {
			image_check.LoadTexture(renderer, actor.view_image_back);
		}
		if (actor.actor_name == "player") {
			if (engine_check.hp_image == "") {
				std::cout << "error: player actor requires an hp_image be defined";
				exit(0);
			}
		}
	}
	player_position = scene_check.modded_player_position;
}
