CXX = clang++
CXXFLAGS = -O3 -Wall -g -std=c++17
INCLUDE_DIRS = -I./$(ProjectDir)/glm/glm -I./rapidjson-1.1.0/include
LIBRARY_DIRS =
LIBRARIES =

# Sources and object files
SOURCES = main.cpp Engine.cpp TemplateDB.cpp SceneDB.cpp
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