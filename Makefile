CXX = clang++
CXXFLAGS = -O3 -Wall -g -std=c++17
INCLUDE_DIRS = -I./$(ProjectDir)/glm/glm \
               -I./$(ProjectDir)/rapidjson-1.1.0/include \
               -I./$(ProjectDir)/SDL2 \
               -I./$(ProjectDir)/SDL_image \
               -I./$(ProjectDir)/SDL_mixer \
               -I./$(ProjectDir)/SDL_ttf
LIBRARY_DIRS = -L$(ProjectDir)/SDL2/lib \
               -L$(ProjectDir)/SDL_image/lib \
               -L$(ProjectDir)/SDL_mixer/lib \
               -L$(ProjectDir)/SDL_ttf/lib
LIBRARIES = -lSDL2 -lSDL2_image -lSDL2_mixer -lSDL2_ttf -lSDL2main

# Sources and object files
SOURCES = main.cpp Engine.cpp TemplateDB.cpp SceneDB.cpp AudioDB.cpp ImageDB.cpp TextDB.cpp Renderer.cpp Input.cpp
OBJECTS = $(SOURCES:.cpp=.o)
TARGET = game_engine_linux

#with tabs now
# Default target: build the executable
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS) $(LIBRARY_DIRS) $(LIBRARIES)

# Rule to compile .cpp files into .o files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -c $< -o $@

# Clean rule: remove object files and executable
clean:
	rm -f $(OBJECTS) $(TARGET)

# Phony target for convenience (not actually files)
.PHONY: clean