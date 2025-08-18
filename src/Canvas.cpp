#include "Canvas.h"
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <thread>
#include <chrono>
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

    if (TTF_Init() == -1) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
        debugLog << "TTF_Init failed: " << TTF_GetError() << "\n";
        font = nullptr; // Ensure font is null if TTF fails
    } else {
        debugLog << "TTF_Init succeeded.\n";
        font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 24);
        if (!font) {
            std::cerr << "TTF_OpenFont failed: " << TTF_GetError() << std::endl;
            debugLog << "Warning: Could not load font, text rendering disabled: " << TTF_GetError() << "\n";
            font = nullptr;
        } else {
            debugLog << "Font loaded successfully.\n";
        }
    }
    pause = false;
    running = true;
    return true;
}

void Canvas::run() {
    while (running) {
        handleEvents();
        update();
        render();
        SDL_Delay(600); // ~60 FPS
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
                } else if (event.key.keysym.sym == SDLK_p) {
                    pause = !pause; // Toggle pause state
                    debugLog << "Pause toggled to: " << (pause ? "true" : "false") << "\n";
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                // Mouse button pressed
                std::cout << "Mouse clicked at: " << event.button.x << ", " << event.button.y << std::endl;
                debugLog << "Mouse clicked at: " << event.button.x << ", " << event.button.y << "\n";
                
                if (event.button.button == SDL_BUTTON_LEFT) {
                    std::cout << "Left click!" << std::endl;
                    debugLog << "Left click!\n";
                    toogleQueue.push({event.button.x, event.button.y});
                    // Add your left-click logic here
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    std::cout << "Right click!" << std::endl;
                    debugLog << "Right click!\n";
                    // Add your right-click logic here
                }
                break;
            case SDL_MOUSEMOTION:
                // Mouse moved (optional - can be spammy)
                // std::cout << "Mouse at: " << event.motion.x << ", " << event.motion.y << std::endl;
                break;
            case SDL_MOUSEWHEEL:
                std::cout << "Mouse wheel" << std::endl;
                debugLog << "Mouse wheel scrolled.\n";
                if (event.wheel.y > 0) {
                    //RECT_SIZE += 10;
                } else if (event.wheel.y < 0) {
                    //RECT_SIZE = std::max((uint32_t)10, RECT_SIZE - 10);
                }
                break;
        }
    }
}

void Canvas::update() {
    debugLog << "Update called. Pause state: " << (pause ? "true" : "false") << "\n";
    // Normal game update logic (when not paused)
    clear(0x00000000);
    static Field field(this);
    while (!toogleQueue.empty()) {
        field.toogleRect(toogleQueue.front().first, toogleQueue.front().second);
        toogleQueue.pop();
    }
    if (!pause) field.game();
    field.draw();
}

void Canvas::render() {
    SDL_UpdateTexture(texture, nullptr, pixels.data(), width * sizeof(uint32_t));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);

    // Draw pause text AFTER copying main texture, but BEFORE presenting
    if (pause) {
        if (font) {
            SDL_Color redColor = {255, 0, 0, 255}; // White, fully opaque
            this->drawText("PAUSE", 10, 10, redColor);
            debugLog << "Drawing PAUSE text in render().\n";
        } else {
            fillRect(10, 10, 50, 20, createColor(255, 255, 255, 255));
            debugLog << "Drawing fallback rectangle for PAUSE in render().\n";
        }
    }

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
    if (font) TTF_CloseFont(font);
    TTF_Quit(); // Ensure TTF is quit even if font load failed
    SDL_Quit();
}

void Canvas::drawText(const std::string& text, int x, int y, SDL_Color color) {
    if (!font) {
        std::cout << "Text rendering not available (font not loaded): " << text << std::endl;
        debugLog << "drawText called but no font: " << text << "\n";
        return;
    }
    
    // std::cout << "Printing: " << text << std::endl; // Moved this to debugLog for less console spam
    debugLog << "Attempting to render text: " << text << " at (" << x << "," << y << ").\n";

    SDL_Surface* surface = TTF_RenderText_Solid(font, text.c_str(), color);
    if (!surface) {
        std::cerr << "TTF_RenderText_Solid failed for text " << text << ": " << TTF_GetError() << std::endl;
        debugLog << "TTF_RenderText_Solid failed: " << TTF_GetError() << "\n";
        return;
    }
    debugLog << "TTF_RenderText_Solid succeeded. Surface size: " << surface->w << "x" << surface->h << "\n";

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        std::cerr << "SDL_CreateTextureFromSurface failed for text " << text << ": " << SDL_GetError() << std::endl;
        debugLog << "SDL_CreateTextureFromSurface failed: " << SDL_GetError() << "\n";
        SDL_FreeSurface(surface);
        return;
    }
    debugLog << "Texture created from surface.\n";

    SDL_Rect dest = {x, y, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, nullptr, &dest);
    debugLog << "Texture rendered to screen.\n";
    
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
    debugLog << "Surface and texture cleaned up.\n";
}