#ifndef ENGINEUTILS_H
#define ENGINEUTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <iostream>
#include <filesystem>
#include <cstdlib>

#include "rapidjson/filereadstream.h"
#include "rapidjson/document.h"

struct Modded_Actor {
	std::string actor_name;
	char view;
	glm::ivec2 position;
	glm::ivec2 velocity;
	bool blocking;
	std::string nearby_dialogue;
	std::string contact_dialogue;
};

namespace fs = std::filesystem;
class EngineUtils {
	public:
		std::string actual_game_start_message = "";
		std::string actual_game_over_bad_message = "";
		std::string actual_game_over_good_message = "";
		int actual_cam_width = 13;
		int actual_cam_height = 9;
		std::vector<Modded_Actor> actual_actors;
		glm::ivec2 modded_player_position;

		static void ReadJsonFile(const std::string& path, rapidjson::Document& out_document)
		{
			FILE* file_pointer = nullptr;
#ifdef _WIN32
			fopen_s(&file_pointer, path.c_str(), "rb");
#else
			file_pointer = fopen(path.c_str(), "rb");
#endif
			char buffer[65536];
			rapidjson::FileReadStream stream(file_pointer, buffer, sizeof(buffer));
			out_document.ParseStream(stream);
			std::fclose(file_pointer);

			if (out_document.HasParseError()) {
				rapidjson::ParseErrorCode errorCode = out_document.GetParseError();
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
		}

		void loadRenderConfig() {
			rapidjson::Document renderDoc;
			EngineUtils::ReadJsonFile("resources/rendering.config", renderDoc);

			if (renderDoc.HasMember("x_resolution")) {
				actual_cam_width = renderDoc["x_resolution"].GetInt();
			}

			if (renderDoc.HasMember("y_resolution")) {
				actual_cam_height = renderDoc["y_resolution"].GetInt();
			}

		}
};

#endif