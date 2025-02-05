CXX = clang++
CXXFLAGS = -O2 -Wall -g
INCLUDE_DIRS = -I./$(ProjectDir)/glm/glm;%(AdditionalIncludeDirectories)
LIBRARY_DIRS = -L./lib
LIBRARIES = -lSomeLibrary  # Replace with actual libraries you need

# Sources and object files
SOURCES = main.cpp Engine.cpp  
OBJECTS = $(SOURCES:.cpp=.o)
TARGET = game_engine_linux

#with tabs now hopefully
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
