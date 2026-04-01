#ifndef ENGINEUTILS_H
#define ENGINEUTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <iostream>
#include <filesystem>
#include <cstdlib>

#include "glm.hpp"
#include "rapidjson/filereadstream.h"
#include "rapidjson/document.h"



namespace fs = std::filesystem;
class EngineUtils {
public:
	std::string actual_game_start_message = "";
	std::string actual_game_over_bad_message = "";
	std::string actual_game_over_good_message = "";
	int actual_cam_width = 0;
	int actual_cam_height = 0;

	static void ReadJsonFile(const std::string& path, rapidjson::Document& out_document)
	{
		FILE* file_pointer = nullptr;
#ifdef _WIN32
		fopen_s(&file_pointer, path.c_str(), "rb");
#else
		file_pointer = fopen(path.c_str(), "rb");
#endif
		if (!file_pointer) {
			std::cerr << "error: could not open file [" << path << "]\n";
			out_document.SetObject(); // safe empty document
			return;
		}
		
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
	}

	void loadRenderConfig() {
		std::string path = "resources/rendering.config";
		if (!std::filesystem::exists(path)) {
			actual_cam_width = 13;
			actual_cam_height = 9;
			return; //if it doesnt exist thats okay
		}

		rapidjson::Document renderDoc;
		EngineUtils::ReadJsonFile("resources/rendering.config", renderDoc);

		if (renderDoc.HasMember("x_resolution")) {
			actual_cam_width = renderDoc["x_resolution"].GetInt();
		}
		else {
			actual_cam_width = 13;
		}

		if (renderDoc.HasMember("y_resolution")) {
			actual_cam_height = renderDoc["y_resolution"].GetInt();
		}
		else {
			actual_cam_height = 9;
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