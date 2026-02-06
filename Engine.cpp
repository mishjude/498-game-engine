#include <string>
#include <iostream>
#include <vector>
#include "Engine.h"
#include "MapHeader.h"
#include "EngineUtils.h"


void Engine::GameLoop()
{
	//initial rendering
	engine_check.checkResourcesDir();
	engine_check.checkGameConfigFile();
	scene_check.loadInitialScene();
	scene_check.loadActorsFromScene(scene_check.file_path);

	//print the new start message if it exists
	if (engine_check.actual_game_start_message != "") {
		std::cout << engine_check.actual_game_start_message << std::endl;
	}

	//checking if reserve fixes buffer overrun

	// Reserve space for the outer vector (height) and the inner vectors (width)
	actual_curr_map.reserve(engine_check.actual_cam_height);

	// Now fill the inner vectors with the required width and default value ' '
	for (int i = 0; i < engine_check.actual_cam_height; ++i) {
		actual_curr_map.push_back(std::vector<char>());
		actual_curr_map[i].reserve(engine_check.actual_cam_width);

		// Initialize each inner vector with ' ' (space character)
		actual_curr_map[i].assign(engine_check.actual_cam_width, ' ');
	}


	player_position = scene_check.modded_player_position;

	//centered on player
	glm::ivec2 cam_pos = glm::ivec2(player_position.x - engine_check.actual_cam_width / 2, player_position.y - engine_check.actual_cam_height / 2);


	for (Modded_Actor& actor : scene_check.actual_actors) {
		scene_check.sorted_actors_by_id.push_back(&actor);  // Store the address of each actor
	}

	std::sort(scene_check.sorted_actors_by_id.begin(), scene_check.sorted_actors_by_id.end(), [](const Modded_Actor* a, const Modded_Actor* b) {
		return a->id < b->id;
		});

	//add in actors
	//if player and actors want to go to same spot, the other actor gets to that spot 
	for (const Modded_Actor& actor : scene_check.actual_actors) {
		//if actor is in bounds
		if (actor.position.x >= cam_pos.x && actor.position.x < cam_pos.x + engine_check.actual_cam_width &&
			actor.position.y >= cam_pos.y && actor.position.y < cam_pos.y + engine_check.actual_cam_height) {
			if (actor.id != scene_check.player_id) { //making sure other actors are updated first
				int actor_x = actor.position.x - cam_pos.x;
				int actor_y = actor.position.y - cam_pos.y;

				if (actual_curr_map[actor_y][actor_x] == ' ') {
					actual_curr_map[actor_y][actor_x] = actor.view;
				}

				/*if (InCameraBounds(actor_y, actor_x)) {
					if (actual_curr_map[actor_y][actor_x] == ' ') {
						actual_curr_map[actor_y][actor_x] = actor.view;
					}
				}*/
			}
		}
	}

	//render player last -- def need some sort of if statement here (or earlier) to make sure players cant move to unwalkable spots
	int player_x = player_position.x - cam_pos.x;
	int player_y = player_position.y - cam_pos.y;
	if (player_x >= 0 && player_x < engine_check.actual_cam_width && player_y >= 0 && player_y < engine_check.actual_cam_height) {
		actual_curr_map[player_y][player_x] = 'p';
	}

	//print map
	for (int k = 0; k < engine_check.actual_cam_height; k++) {
		for (int l = 0; l < engine_check.actual_cam_width; l++) {
			std::cout << actual_curr_map[k][l];
		}
		std::cout << std::endl;
	}

	//std::cout << initial_render << std::endl;
	std::cout << "health : " << player_health << ", score : " << player_score << std::endl;
	std::cout << "Please make a decision..." << std::endl;
	std::cout << "Your options are \"n\", \"e\", \"s\", \"w\", \"quit\"" << std::endl;



	while (running) {

		Input();

		Update();

		if (running) {
			Render();
		}

		invalid = false;


	}
}

void Engine::Input()
{
	std::cin >> user_input;
}

void Engine::Update()
{
	glm::ivec2 cam_pos = glm::ivec2(player_position.x - engine_check.actual_cam_width / 2, player_position.y - engine_check.actual_cam_height / 2);

	////NPC movement
	//for (Modded_Actor& actor : scene_check.actual_actors) {
	//	if (actor.id != scene_check.player_id) {
	//		glm::ivec2 new_position = actor.position + actor.velocity;
	//		if (new_position != actor.position) { //if its a non-moving actor no need to check 
	//			if (Is_Valid_Move(new_position)) {
	//				//reset prev position
	//				int actor_x = actor.position.x - cam_pos.x;
	//				int actor_y = actor.position.y - cam_pos.y;

	//				if (InCameraBounds(actor_y, actor_x)) {
	//					if (actor.position.x >= cam_pos.x && actor.position.x < cam_pos.x + engine_check.actual_cam_width &&
	//						actor.position.y >= cam_pos.y && actor.position.y < cam_pos.y + engine_check.actual_cam_height) {
	//						actual_curr_map[actor_y][actor_x] = ' ';
	//					}
	//				}
	//				actor.position = new_position;
	//				actor_x = actor.position.x - cam_pos.x;
	//				actor_y = actor.position.y - cam_pos.y;
	//				if (InCameraBounds(actor_y, actor_x)) {
	//					if (actor.position.x >= cam_pos.x && actor.position.x < cam_pos.x + engine_check.actual_cam_width &&
	//						actor.position.y >= cam_pos.y && actor.position.y < cam_pos.y + engine_check.actual_cam_height) {
	//						actual_curr_map[actor_y][actor_x] = actor.view;
	//					}
	//				}
	//				if (actor.position == player_position) {
	//					contact = actor.view;
	//				}
	//			}
	//			else {
	//				//reverse velocity
	//				actor.velocity = -actor.velocity;
	//			}
	//		}

	//	}
	//}
	for (Modded_Actor& actor : scene_check.actual_actors) {
		if (actor.id == scene_check.player_id)
			continue;

		glm::ivec2 new_position = actor.position + actor.velocity;

		if (new_position != actor.position) {
			if (Is_Valid_Move(new_position)) {
				actor.position = new_position;
			}
			else {
				actor.velocity = -actor.velocity;
			}
		}
	}

	glm::ivec2 new_player_position = player_position;

	if (user_input == "quit") {
		if (engine_check.actual_game_over_bad_message != "") {
			std::cout << engine_check.actual_game_over_bad_message;
		}
		running = false;
	}
	else if (user_input == "n") {
		//width
		int wall_x = engine_check.actual_cam_width / 2;
		//height
		int wall_y = engine_check.actual_cam_height / 2 - 1;

		//NOTE!! hardcoded map is coded to be [height][width], so y then x
		//current map is the same -> use current map instead to account for actors

		//adjust to check if an actor is a blocking actor or not 

		if (InCameraBounds(wall_y, wall_x)) {
			if (actual_curr_map[wall_y][wall_x] == ' ') {
				new_player_position += glm::ivec2(0, -1);
			}
			else if (actual_curr_map[wall_y][wall_x] == 'S' || actual_curr_map[wall_y][wall_x] == 'w' || actual_curr_map[wall_y][wall_x] == 'd') {
				contact = actual_curr_map[wall_y][wall_x];
				new_player_position += glm::ivec2(0, -1);
			}
		}
	}
	else if (user_input == "e") {
		//width
		int wall_x = engine_check.actual_cam_width / 2 + 1;
		//height
		int wall_y = engine_check.actual_cam_height / 2;

		if (InCameraBounds(wall_y, wall_x)) {
			if (actual_curr_map[wall_y][wall_x] == ' ') {
				new_player_position += glm::ivec2(1, 0);
			}
			else if (actual_curr_map[wall_y][wall_x] == 'S' || actual_curr_map[wall_y][wall_x] == 'w' || actual_curr_map[wall_y][wall_x] == 'd') {
				contact = actual_curr_map[wall_y][wall_x];
				new_player_position += glm::ivec2(1, 0);
			}
		}	
	}
	else if (user_input == "s") {
		//width
		int wall_x = engine_check.actual_cam_width / 2;
		//height
		int wall_y = engine_check.actual_cam_height / 2 + 1;

		if (InCameraBounds(wall_y, wall_x)) {
			if (actual_curr_map[wall_y][wall_x] == ' ') {
				new_player_position += glm::ivec2(0, 1);
			}
			else if (actual_curr_map[wall_y][wall_x] == 'S' || actual_curr_map[wall_y][wall_x] == 'w' || actual_curr_map[wall_y][wall_x] == 'd') {
				contact = actual_curr_map[wall_y][wall_x];
				new_player_position += glm::ivec2(0, 1);
			}
		}	
	}
	else if (user_input == "w") {
		//width
		int wall_x = engine_check.actual_cam_width / 2 - 1;
		//height
		int wall_y = engine_check.actual_cam_height / 2;

		if (InCameraBounds(wall_y, wall_x)) {
			if (actual_curr_map[wall_y][wall_x] == ' ') {
				new_player_position += glm::ivec2(-1, 0);
			}
			else if (actual_curr_map[wall_y][wall_x] == 'S' || actual_curr_map[wall_y][wall_x] == 'w' || actual_curr_map[wall_y][wall_x] == 'd') {
				contact = actual_curr_map[wall_y][wall_x];
				new_player_position += glm::ivec2(-1, 0);
			}
		}
	}

	if (Is_Valid_Move(new_player_position)) {
		player_position = new_player_position;
	}

}

bool Engine::Is_Valid_Move(const glm::ivec2& new_position)
{
	for (const Modded_Actor& actor : scene_check.actual_actors) {
		if (actor.position == new_position && actor.blocking) {
			return false;
		}
	}
	return true;
}


bool Engine::InCameraBounds(int y, int x) const {
	return y >= 0 && y < actual_curr_map.size() &&
		x >= 0 && x < actual_curr_map[y].size();
}

void Engine::Render()
{
	//centered on player
	glm::ivec2 cam_pos = glm::ivec2(player_position.x - engine_check.actual_cam_width / 2, player_position.y - engine_check.actual_cam_height / 2);

	//reset map?
	for (int i = 0; i < actual_curr_map.size(); i++) {
		for (int j = 0; j < actual_curr_map[i].size(); j++) {
			actual_curr_map[i][j] = ' ';
		}
	}

	struct ActorInteraction {
		const Modded_Actor* actor;
		InteractionType type;
	};

	std::vector<ActorInteraction> interactions;
	int player_x = player_position.x - cam_pos.x;
	int player_y = player_position.y - cam_pos.y;

	//add in actors
	//if player and actors want to go to same spot, the other actor gets to that spot 
	for (const Modded_Actor* actor : scene_check.sorted_actors_by_id) {
		int actor_x = actor->position.x - cam_pos.x;
		int actor_y = actor->position.y - cam_pos.y;
		//if actor is in bounds
		if (actor->position.x >= cam_pos.x && actor->position.x < cam_pos.x + engine_check.actual_cam_width &&
			actor->position.y >= cam_pos.y && actor->position.y < cam_pos.y + engine_check.actual_cam_height) {
			if (actor->id != scene_check.player_id) { //making sure other actors are updated first
				//if it's empty, render them in
				if (actual_curr_map[actor_y][actor_x] == ' ') {
					actual_curr_map[actor_y][actor_x] = actor->view;
				}
				/*if (InCameraBounds(actor_y, actor_x)) {
					if (actual_curr_map[actor_y][actor_x] == ' ') {
						actual_curr_map[actor_y][actor_x] = actor->view;
					}
				}*/
				//maybe check here if they're adjacent to the player ?
				//top left corner 
				//if (actor_x == player_x - 1 && actor_y == player_y - 1) {
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				//else if (actor_x == player_x && actor_y == player_y - 1) { //up
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				//else if (actor_x == player_x + 1 && actor_y == player_y - 1) { //top right corner
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				//else if (actor_x == player_x - 1 && actor_y == player_y) { //left
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				//else if (actor_x == player_x + 1 && actor_y == player_y) { //right
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				//else if (actor_x == player_x - 1 && actor_y == player_y + 1) { //bottom left corner
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				//else if (actor_x == player_x + 1 && actor_y == player_y + 1) { //bottom right
				//	interactions.push_back({ actor, InteractionType::Nearby });
				//	//adjacent_actors.push_back(actor);
				//}
				glm::ivec2 delta = actor->position - player_position;

				if (delta == glm::ivec2(-1, 0) ||   // west
					delta == glm::ivec2(1, 0) ||   // east
					delta == glm::ivec2(0, -1) ||   // north
					delta == glm::ivec2(0, 1) ||   // south
					delta == glm::ivec2(-1, -1) ||
					delta == glm::ivec2(1, -1) ||
					delta == glm::ivec2(-1, 1) ||
					delta == glm::ivec2(1, 1)) {
					interactions.push_back({ actor, InteractionType::Nearby });
				}


				if (actor->view == contact) {

					if (actor_x == player_x && actor_y == player_y) {
						interactions.push_back({ actor, InteractionType::Contact });
						//adjacent_actors.push_back(actor);
					}

				}
			}
		}
	}

	//render player last 
	if (InCameraBounds(player_y, player_x)) {
		actual_curr_map[player_y][player_x] = 'p';
	}

	//print map
	for (int k = 0; k < actual_curr_map.size(); k++) {
		for (int l = 0; l < actual_curr_map[k].size(); l++) {
			std::cout << actual_curr_map[k][l];
		}
		std::cout << '\n';
	}


	//checking for substrings
	std::string score = "[score up]";
	std::string health = "[health down]";
	std::string win = "[you win]";
	std::string lose = "[game over]";

	//if prompting next steps or not
	bool cont = true;
	bool won = false;
	bool lost = false;

	//checking for nearby dialogue (in the order they appear)
	std::sort(interactions.begin(), interactions.end(),
		[](const ActorInteraction& a, const ActorInteraction& b) {
			return a.actor->id < b.actor->id;
		});


	for (const ActorInteraction& interaction : interactions) {
		const Modded_Actor* actor = interaction.actor;
		if (interaction.type == InteractionType::Nearby && !actor->nearby_dialogue.empty()) {
			std::cout << actor->nearby_dialogue << '\n';

			if (actor->nearby_dialogue.find(score) != std::string::npos) {
				bool found = false;
				for (int j = 0; j < alr_score_up.size(); j++) {
					if (actor == alr_score_up[j]) {// if it's in there, don't increase score
						found = true;
					}
				}

				if (!found) {
					player_score++;
					alr_score_up.push_back(actor);
				}
			}
			else if (actor->nearby_dialogue.find(health) != std::string::npos) {
				player_health--;
			}
		}
		else if (interaction.type == InteractionType::Contact &&
			!actor->contact_dialogue.empty()) {

			std::cout << actor->contact_dialogue << '\n';

			if (actor->contact_dialogue.find(win) != std::string::npos) {
				cont = false;
				won = true;
			}
			else if (actor->contact_dialogue.find(lose) != std::string::npos) {
				cont = false;
				lost = true;
			}
		}
	}
	
	//reset so it doesnt print every time
	contact_msg = "";
	contact = ' ';

	std::cout << "health : " << player_health << ", score : " << player_score << std::endl;

	//prompting next steps
	if (cont && player_health > 0) {
		std::cout << "Please make a decision..." << std::endl;
		std::cout << "Your options are \"n\", \"e\", \"s\", \"w\", \"quit\"" << std::endl;
	}
	else if (won) {
		if (engine_check.actual_game_over_good_message != "") {
			std::cout << engine_check.actual_game_over_good_message;
		}
		exit(0);
	}
	else if (lost) {
		if (engine_check.actual_game_over_bad_message != "") {
			std::cout << engine_check.actual_game_over_bad_message;
		}
		exit(0);
	}
	else if (player_health <= 0) {
		if (engine_check.actual_game_over_bad_message != "") {
			std::cout << engine_check.actual_game_over_bad_message;
		}
		exit(0);
	}
}