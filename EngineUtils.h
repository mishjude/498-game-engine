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
	float actual_cam_width = 0;
	float actual_cam_height = 0;

	//sdl stuff
	std::string actual_game_title = "";
	Uint8 clear_r = 255;
	Uint8 clear_g = 255;
	Uint8 clear_b = 255;
	std::string font_name = "";
	float zoom_factor = 1.0f;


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

		actual_game_title = gameDoc.HasMember("game_title") ? gameDoc["game_title"].GetString() : "";
		font_name = gameDoc.HasMember("font") ? gameDoc["font"].GetString() : "";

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

		
		if (renderDoc.HasMember("zoom_factor") && renderDoc["zoom_factor"].IsNumber()) {
			zoom_factor = renderDoc["zoom_factor"].GetFloat();
		}
	}
};

#endif