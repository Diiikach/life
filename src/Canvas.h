#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <queue>
#include <cstdint>
#include <string>
#include "Logger.h"

class Canvas {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Texture* texture;
    SDL_Surface* surface;
    TTF_Font* font;
    
    int width;
    int height;
    std::vector<uint32_t> pixels;
    std::queue<std::pair<int, int>> toogleQueue;
    
    bool running;
    bool pause;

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
    
    // Pixel manipulation
    void setPixel(int x, int y, uint32_t color);
    uint32_t getPixel(int x, int y) const;
    void clear(uint32_t color = 0x000000FF);
    void fillRect(int x, int y, int w, int h, uint32_t color);
    void drawText(const std::string& text, int x, int y, SDL_Color color);
    
    // Utility
    uint32_t createColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    bool isRunning() const { return running; }
    int getWidth() const { return this->width; }
    int getHeight() const {return this->height; }
};



