CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SDL2_CFLAGS = $(shell sdl2-config --cflags)
SDL2_LIBS = $(shell sdl2-config --libs) -lSDL2_ttf
SDL2_TTF_FLAGS = $(SDL2_LIBS)

TARGET = PixelCanvas
SRCDIR = src
BUILDDIR = build
SOURCES = src/main.cpp src/Canvas.cpp src/Field.cpp src/Logger.cpp src/Params.cpp
OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(BUILDDIR)/%.o)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(SDL2_TTF_FLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(SDL2_CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILDDIR) $(TARGET)

.PHONY: clean


