#ifndef ENGINEUTILS_H
#define ENGINEUTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <vector>

#include "glm.hpp"
#include "rapidjson/filereadstream.h"
#include "rapidjson/document.h"
#include "AudioDB.h"



namespace fs = std::filesystem;
class EngineUtils {
public:
	std::string actual_game_start_message = "";
	std::string actual_game_over_bad_message = "";
	std::string actual_game_over_good_message = "";
	float actual_cam_width = 0;
	float actual_cam_height = 0;

	//sdl stuff
	std::string actual_game_title = "";
	Uint8 clear_r = 255;
	Uint8 clear_g = 255;
	Uint8 clear_b = 255;
	std::vector<std::string> actual_intro_images;
	std::string font_name = "";
	std::vector<std::string> actual_intro_text;
	std::string title_music = "";
	std::string gameplay_audio;
	std::string hp_image = "";
	std::string game_lose_image = "";
	std::string game_win_image = "";
	std::string game_lose_audio = "";
	std::string game_win_audio = "";
	glm::vec2 cam_offset = glm::vec2(0,0);
	float zoom_factor = 1.0f;
	float player_movement_speed = 0.02f;
	float cam_ease_factor = 1.0f;
	bool x_scale_actor_flipping_on_movement = false;
	std::string score_sfx = "";
	AudioDB	audio_db;


	static void ReadJsonFile(const std::string& path, rapidjson::Document& out_document)
	{
		FILE* file_pointer = nullptr;
#ifdef _WIN32
		fopen_s(&file_pointer, path.c_str(), "rb");
#else
		file_pointer = fopen(path.c_str(), "rb");
#endif
		if (!file_pointer) {
			std::cout << "error: could not open file [" << path << "]\n";
			out_document.SetObject(); // safe empty document
			return;
		}
		
		char buffer[65536];
		rapidjson::FileReadStream stream(file_pointer, buffer, sizeof(buffer));
		out_document.ParseStream(stream);
		std::fclose(file_pointer);

		if (out_document.HasParseError()) {
			std::cout << "error parsing json at [" << path << "]" << std::endl;
			exit(0);
		}
	}
	void checkResourcesDir() {
		if (!fs::exists("resources") || !fs::is_directory("resources")) {
			std::cout << "error: resources/ missing";
			exit(0);
		}
	}

	void checkGameConfigFile() {
		if (!fs::exists("resources/game.config")) {
			std::cout << "error: resources/game.config missing";
			exit(0);
		}
		else {
			loadGameConfig();
			loadRenderConfig();
		}
	}

	void loadGameConfig() {
		rapidjson::Document gameDoc;
		EngineUtils::ReadJsonFile("resources/game.config", gameDoc);

		if (gameDoc.HasMember("game_start_message")) {
			actual_game_start_message = gameDoc["game_start_message"].GetString();
		}
		if (gameDoc.HasMember("game_over_bad_message")) {
			actual_game_over_bad_message = gameDoc["game_over_bad_message"].GetString();
		}
		if (gameDoc.HasMember("game_over_good_message")) {
			actual_game_over_good_message = gameDoc["game_over_good_message"].GetString();
		}

		actual_game_title = gameDoc.HasMember("game_title") ? gameDoc["game_title"].GetString() : "";

		if (gameDoc.HasMember("intro_image") && gameDoc["intro_image"].IsArray()) {
			const rapidjson::Value& introImages = gameDoc["intro_image"];
			for (rapidjson::SizeType i = 0; i < introImages.Size(); i++) {
				if (introImages[i].IsString()) {
					actual_intro_images.push_back(introImages[i].GetString());
				}
			}
		}

		if (gameDoc.HasMember("intro_text") && gameDoc["intro_text"].IsArray()) {
			const rapidjson::Value& introText = gameDoc["intro_text"];
			for (rapidjson::SizeType i = 0; i < introText.Size(); i++) {
				if (introText[i].IsString()) {
					actual_intro_text.push_back(introText[i].GetString());
				}
			}
		}

		font_name = gameDoc.HasMember("font") ? gameDoc["font"].GetString() : "";

		title_music = gameDoc.HasMember("intro_bgm") ? gameDoc["intro_bgm"].GetString() : "";

		if (gameDoc.HasMember("gameplay_audio") && gameDoc["gameplay_audio"].IsString()) {
			gameplay_audio = gameDoc["gameplay_audio"].GetString();
		}

		if (gameDoc.HasMember("hp_image") && gameDoc["hp_image"].IsString()) {
			hp_image = gameDoc["hp_image"].GetString();
		}

		if (gameDoc.HasMember("game_over_bad_image") && gameDoc["game_over_bad_image"].IsString()) {
			game_lose_image = gameDoc["game_over_bad_image"].GetString();
		}

		if (gameDoc.HasMember("game_over_good_image") && gameDoc["game_over_good_image"].IsString()) {
			game_win_image = gameDoc["game_over_good_image"].GetString();
		} 

		if (gameDoc.HasMember("game_over_bad_audio") && gameDoc["game_over_bad_audio"].IsString()) {
			game_lose_audio = gameDoc["game_over_bad_audio"].GetString();
		}

		if (gameDoc.HasMember("game_over_good_audio") && gameDoc["game_over_good_audio"].IsString()) {
			game_win_audio = gameDoc["game_over_good_audio"].GetString();
		}

		if (gameDoc.HasMember("player_movement_speed") && gameDoc["player_movement_speed"].IsNumber()) {
			player_movement_speed = gameDoc["player_movement_speed"].GetFloat();
		}

		if (gameDoc.HasMember("score_sfx") && gameDoc["score_sfx"].IsString()) {
			score_sfx = gameDoc["score_sfx"].GetString();
		}
	}

	void loadRenderConfig() {
		std::string path = "resources/rendering.config";
		if (!std::filesystem::exists(path)) {
			actual_cam_width = 640;
			actual_cam_height = 360;
			clear_r = 255;
			clear_g = 255;
			clear_b = 255;
			return; //if it doesnt exist thats okay
		}

		rapidjson::Document renderDoc;
		EngineUtils::ReadJsonFile("resources/rendering.config", renderDoc);

		actual_cam_width = renderDoc.HasMember("x_resolution") ? renderDoc["x_resolution"].GetFloat() : 640;
		actual_cam_height = renderDoc.HasMember("y_resolution") ? renderDoc["y_resolution"].GetFloat() : 360;

		clear_r = renderDoc.HasMember("clear_color_r") ? renderDoc["clear_color_r"].GetInt() : 255;
		clear_g = renderDoc.HasMember("clear_color_g") ? renderDoc["clear_color_g"].GetInt() : 255;
		clear_b = renderDoc.HasMember("clear_color_b") ? renderDoc["clear_color_b"].GetInt() : 255;

		if (renderDoc.HasMember("cam_offset_x") && renderDoc["cam_offset_x"].IsNumber()) {
			cam_offset.x = renderDoc["cam_offset_x"].GetFloat();
		}

		if (renderDoc.HasMember("cam_offset_y") && renderDoc["cam_offset_y"].IsNumber()) {
			cam_offset.y = renderDoc["cam_offset_y"].GetFloat();
		}

		if (renderDoc.HasMember("zoom_factor") && renderDoc["zoom_factor"].IsNumber()) {
			zoom_factor = renderDoc["zoom_factor"].GetFloat();
		}

		if (renderDoc.HasMember("cam_ease_factor") && renderDoc["cam_ease_factor"].IsNumber()) {
			cam_ease_factor = renderDoc["cam_ease_factor"].GetFloat();
		}

		if (renderDoc.HasMember("x_scale_actor_flipping_on_movement") && renderDoc["x_scale_actor_flipping_on_movement"].IsBool()) {
			x_scale_actor_flipping_on_movement = renderDoc["x_scale_actor_flipping_on_movement"].GetBool();
		}
	}

	static std::string obtain_word_after_phrase(const std::string& input, const std::string& phrase) {
		size_t pos = input.find(phrase);
		if (pos == std::string::npos) {
			return ""; // Phrase not found
		}
		pos += phrase.length(); // Move past the phrase
		// Skip any whitespace after the phrase
		while (pos < input.length() && std::isspace(input[pos])) {
			++pos;
		}

		if (pos == input.size()) {
			return ""; // No word after the phrase
		}

		size_t endPos = pos; 
		while (endPos < input.size() && !std::isspace(input[endPos])) {
			++endPos;
		}
		
		return input.substr(pos, endPos - pos);
	}
};

#endif