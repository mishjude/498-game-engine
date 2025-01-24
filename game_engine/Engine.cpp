#include <string>
#include <iostream>
#include "Engine.h"
#include "MapHeader.h"

void Engine::GameLoop()
{
	//initial rendering
	std::cout << game_start_message << std::endl;
	std::cout << initial_render << std::endl;
	std::cout << "health: " << player_health << ", score: " << player_score << std::endl;
	std::cout << "Please make a decision..." << std::endl;
	std::cout << "Your options are \"n\", \"e\", \"s\", \"w\", \"quit\"" << std::endl;

	while (running) {

		Input();

		Update();

		Render();
		
	}
}

void Engine::Input()
{
	std::cin >> user_input;
}

void Engine::Update()
{
	
	if (user_input == "quit") {
		std::cout << game_over_bad_message;
		running = false;
	}
	else if (user_input == "n") {
		player_position += glm::ivec2(0, -1);
	}
	else if (user_input == "e") {
		player_position += glm::ivec2(1, 0);
	}
	else if (user_input == "s") {
		player_position += glm::ivec2(0, 1);
	}
	else if (user_input == "w") {
		player_position += glm::ivec2(-1, 0);
	}


}

void Engine::Render()
{
	//centered on player
	glm::ivec2 cam_pos = glm::ivec2(player_position.x - cam_width / 2, player_position.y - cam_height / 2);

	//initialise to empty
	char current_map[13][9] = {};

	//hardcoded map view
	for (int i = cam_pos.y; i < cam_pos.y + cam_height; i++) {
		for (int j = cam_pos.x; j < cam_pos.x + cam_width; j++) {

			current_map[i - cam_pos.y][j - cam_pos.x] = hardcoded_map[i][j]; //this fsr isn't storing correctly
			std::cout << hardcoded_map[i][j]; //but printing it is fine
		}
		std::cout << std::endl;
	}

	//add in actors
	for (Actor& actor : hardcoded_actors) {
		//adjust player
		if (actor.actor_name == "player") {
			current_map[player_position.x][player_position.y] = actor.view;
		}
		else if (actor.position.x >= cam_pos.x && actor.position.x < cam_pos.x + cam_width &&
			actor.position.y >= cam_pos.y && actor.position.y < cam_pos.y + cam_height) { //if not player, print if in bounds
			int render_x = actor.position.x - cam_pos.x;
			int render_y = actor.position.y - cam_pos.y;

			current_map[render_y][render_x] = actor.view;
		}
		
	}

	////print map
	////not printing correctly--are my bounds wrong????
	//for (int k = 0; k < cam_height; k++) {
	//	for (int l = 0; l < cam_width; l++) {
	//		std::cout << current_map[k][l];
	//	}
	//	std::cout << std::endl;
	//}

}
