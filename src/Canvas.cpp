#include "Canvas.h"
#include <iostream>
#include "Logger.h"
#include "Field.h"
#include "Params.h"

Canvas::Canvas(int w, int h, const char* title) 
    : window(nullptr), renderer(nullptr), texture(nullptr), surface(nullptr),
      width(w), height(h), running(false) {
    pixels.resize(width * height, 0x000000FF);
}

Canvas::~Canvas() {
    cleanup();
}

bool Canvas::init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    window = SDL_CreateWindow("Pixel Canvas", 
                             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                             width, height, SDL_WINDOW_SHOWN);
    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                               SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!texture) {
        std::cerr << "Texture could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    running = true;
    return true;
}

void Canvas::run() {
    while (running) {
        handleEvents();
        update();
        render();
        SDL_Delay(64); // ~60 FPS
    }
}

void Canvas::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                // Mouse button pressed
                std::cout << "Mouse clicked at: " << event.button.x << ", " << event.button.y << std::endl;
                
                if (event.button.button == SDL_BUTTON_LEFT) {
                    std::cout << "Left click!" << std::endl;
                    // Add your left-click logic here
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    std::cout << "Right click!" << std::endl;
                    // Add your right-click logic here
                }
                break;
            case SDL_MOUSEMOTION:
                // Mouse moved (optional - can be spammy)
                // std::cout << "Mouse at: " << event.motion.x << ", " << event.motion.y << std::endl;
                break;
            case SDL_MOUSEWHEEL:
                std::cout << "Mouse wheel" << std::endl;
                if (event.wheel.y > 0) {
                    RECT_SIZE += 10;
                } else if (event.wheel.y < 0) {
                    RECT_SIZE = std::max((uint32_t)10, RECT_SIZE - 10);
                }
            break;
        }
    }
}

void Canvas::update() {
    clear(0x00000000);
    debugLog.setMode(1);
    Field field(this);
    field.draw();
}

void Canvas::render() {
    SDL_UpdateTexture(texture, nullptr, pixels.data(), width * sizeof(uint32_t));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

void Canvas::setPixel(int x, int y, uint32_t color) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        pixels[y * width + x] = color;
    }
}

uint32_t Canvas::getPixel(int x, int y) const {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        return pixels[y * width + x];
    }
    return 0;
}

void Canvas::clear(uint32_t color) {
    std::fill(pixels.begin(), pixels.end(), color);
}

void Canvas::fillRect(int x, int y, int w, int h, uint32_t color) {
    for (int py = y; py < y + h && py < height; py++) {
        for (int px = x; px < x + w && px < width; px++) {
            setPixel(px, py, color);
        }
    }
}

uint32_t Canvas::createColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return (a << 24) | (r << 16) | (g << 8) | b;
}

void Canvas::cleanup() {
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}
