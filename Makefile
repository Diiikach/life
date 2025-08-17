CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SDL2_FLAGS = $(shell sdl2-config --cflags --libs)
SDL2_TTF_FLAGS = $(shell sdl2-config --cflags --libs) -lSDL2_ttf

TARGET = PixelCanvas
SRCDIR = src
BUILDDIR = build
SOURCES = src/main.cpp src/Canvas.cpp src/Unit.cpp src/Field.cpp src/Logger.cpp src/Params.cpp
OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(BUILDDIR)/%.o)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(SDL2_TTF_FLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILDDIR) $(TARGET)

.PHONY: clean


