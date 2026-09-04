#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <vector>
#include <queue>
#include <cstdint>
#include <string>
#include <memory>
#include "Logger.h"

class Field;

struct PaintEvent {
    int x;
    int y;
    bool erase;
};

class Canvas {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    TTF_Font* font;
    std::unique_ptr<Field> field;

    int width;
    int height;
    std::queue<PaintEvent> paintQueue;

    bool running;
    bool pause;
    bool leftMouseDown;
    bool rightMouseDown;
    Uint32 lastStepTime;
    Uint32 genIntervalMs;
    int generation;
    int lastPopulation;

public:
    Canvas(int w, int h, const char* title = "Pixel Canvas");
    ~Canvas();

    // Core functionality
    bool init();
    void run();
    void handleEvents();
    void update();
    void render();
    void cleanup();

    void drawText(const std::string& text, int x, int y, SDL_Color color);

    // Batch rendering of rectangles with a single color (uses GPU accelerated renderer)
    void renderRects(const std::vector<SDL_Rect>& rects, SDL_Color color);
    // Draws a viewport-aligned grid: cellSize/offsets are already zoom-scaled
    // screen-space values, offsetX/Y being the screen position of world (0,0).
    void renderGrid(double cellSize, double offsetX, double offsetY, SDL_Color color);
    void renderRectOutline(SDL_Rect rect, SDL_Color color);
    bool isRunning() const { return running; }
    int getWidth() const { return this->width; }
    int getHeight() const {return this->height; }
};



