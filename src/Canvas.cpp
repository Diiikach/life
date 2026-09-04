#include "Canvas.h"
#include <SDL_ttf.h>
#include <iostream>
#include <thread>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include "Logger.h"
#include "Field.h"
#include "Params.h"

Canvas::Canvas(int w, int h, const char* title)
        : window(nullptr), renderer(nullptr), font(nullptr), field(nullptr),
            width(w), height(h), paintQueue(), running(false), pause(false),
            leftMouseDown(false), rightMouseDown(false), lastStepTime(0),
            genIntervalMs(400), generation(0), lastPopulation(0) {
    (void)title;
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
    
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }

    if (TTF_Init() == -1) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
        debugLog << "TTF_Init failed: " << TTF_GetError() << "\n";
        font = nullptr; // Ensure font is null if TTF fails
    } else {
        debugLog << "TTF_Init succeeded.\n";
        font = TTF_OpenFont("/Library/Fonts/Arial Unicode.ttf", 24);
        if (!font) {
            std::cerr << "TTF_OpenFont failed: " << TTF_GetError() << std::endl;
            debugLog << "Warning: Could not load font, text rendering disabled: " << TTF_GetError() << "\n";
            font = nullptr;
        } else {
            debugLog << "Font loaded successfully.\n";
        }
    }
    field = std::make_unique<Field>(this);
    pause = false;
    running = true;
    lastStepTime = SDL_GetTicks();
    return true;
}

void Canvas::run() {
    // Input handling and rendering always run at a responsive ~60 FPS so
    // panning/painting feel smooth; the life simulation itself only steps
    // once every GEN_INTERVAL_MS so generations stay visible one at a time.
    while (running) {
        handleEvents();
        update();
        render();
        SDL_Delay(16);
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
                    std::cout << "Pause toggled to: " << (pause ? "true" : "false") << "\n";
                } else if (event.key.keysym.sym == SDLK_EQUALS || event.key.keysym.sym == SDLK_KP_PLUS) {
                    genIntervalMs = genIntervalMs > 60u ? genIntervalMs - 40u : 20u;
                } else if (event.key.keysym.sym == SDLK_MINUS || event.key.keysym.sym == SDLK_KP_MINUS) {
                    genIntervalMs = std::min(2000u, genIntervalMs + 40u);
                } else if (event.key.keysym.sym >= SDLK_1 && event.key.keysym.sym <= SDLK_4) {
                    if (pause) {
                        int mx, my;
                        SDL_GetMouseState(&mx, &my);
                        field->placePattern(mx, my, event.key.keysym.sym - SDLK_1);
                    }
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                debugLog << "Mouse button down at: " << event.button.x << ", " << event.button.y << "\n";
                if (event.button.button == SDL_BUTTON_LEFT) {
                    leftMouseDown = true;
                    if (pause) {
                        bool erase = (SDL_GetModState() & KMOD_SHIFT) != 0;
                        paintQueue.push({event.button.x, event.button.y, erase});
                    }
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    rightMouseDown = true;
                }
                break;
            case SDL_MOUSEBUTTONUP:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    leftMouseDown = false;
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    rightMouseDown = false;
                }
                break;
            case SDL_MOUSEMOTION:
                if (rightMouseDown) {
                    field->panCamera(event.motion.xrel * static_cast<int>(PAN_SPEED),
                                      event.motion.yrel * static_cast<int>(PAN_SPEED));
                }
                if (pause && leftMouseDown) {
                    // Fast drags can move the cursor further than one cell
                    // between two motion events, so interpolate along the
                    // segment to avoid gaps in the painted line.
                    bool erase = (SDL_GetModState() & KMOD_SHIFT) != 0;
                    int step = std::max(1, static_cast<int>(RECT_SIZE) / 2);
                    int dist = std::max(std::abs(event.motion.xrel), std::abs(event.motion.yrel));
                    int steps = std::max(1, dist / step);
                    int startX = event.motion.x - event.motion.xrel;
                    int startY = event.motion.y - event.motion.yrel;
                    for (int i = 1; i <= steps; i++) {
                        int px = startX + event.motion.xrel * i / steps;
                        int py = startY + event.motion.yrel * i / steps;
                        paintQueue.push({px, py, erase});
                    }
                }
                break;
            case SDL_MOUSEWHEEL: {
                int mx, my;
                SDL_GetMouseState(&mx, &my);
                field->zoomAt(mx, my, event.wheel.y);
                break;
            }
        }
    }
}

void Canvas::update() {
    debugLog << "Update called. Pause state: " << (pause ? "true" : "false") << "\n";
    while (!paintQueue.empty()) {
        const PaintEvent& e = paintQueue.front();
        field->paintRect(e.x, e.y, e.erase);
        paintQueue.pop();
    }
    Uint32 now = SDL_GetTicks();
    if (!pause && now - lastStepTime >= genIntervalMs) {
        lastPopulation = field->game();
        generation++;
        lastStepTime = now;
    }
}

void Canvas::render() {
    SDL_SetRenderDrawColor(renderer, 8, 9, 14, 255);
    SDL_RenderClear(renderer);

    field->draw();

    SDL_Color hudColor{200, 205, 215, 255};
    drawText("Gen: " + std::to_string(generation), 10, 10, hudColor);
    drawText("Pop: " + std::to_string(lastPopulation), 10, 30, hudColor);
    drawText("Speed: " + std::to_string(genIntervalMs) + "ms/gen", 10, 50, hudColor);

    if (pause) {
        if (font) {
            SDL_Color redColor = {255, 0, 0, 255};
            this->drawText("PAUSE", 10, 75, redColor);
        } else {
            SDL_Rect r{10, 75, 50, 20};
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }

    SDL_RenderPresent(renderer);
}

void Canvas::cleanup() {
    field.reset();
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

void Canvas::renderRects(const std::vector<SDL_Rect>& rects, SDL_Color color) {
    if (!renderer || rects.empty()) return;

    // Preserve previous draw color
    Uint8 prevR, prevG, prevB, prevA;
    SDL_GetRenderDrawColor(renderer, &prevR, &prevG, &prevB, &prevA);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRects(renderer, rects.data(), static_cast<int>(rects.size()));

    // restore previous draw color
    SDL_SetRenderDrawColor(renderer, prevR, prevG, prevB, prevA);
}

void Canvas::renderRectOutline(SDL_Rect rect, SDL_Color color) {
    if (!renderer) return;
    Uint8 prevR, prevG, prevB, prevA;
    SDL_GetRenderDrawColor(renderer, &prevR, &prevG, &prevB, &prevA);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, prevR, prevG, prevB, prevA);
}

void Canvas::renderGrid(double cellSize, double offsetX, double offsetY, SDL_Color color) {
    if (!renderer || cellSize < 1.0) return; // too dense to be visually meaningful

    Uint8 prevR, prevG, prevB, prevA;
    SDL_GetRenderDrawColor(renderer, &prevR, &prevG, &prevB, &prevA);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

    // Lines sit at world cell boundaries (k * cellSize + offset); iterate by
    // boundary index rather than stepping in screen pixels so this stays
    // correct for fractional zoom instead of drifting.
    int kStart = static_cast<int>(std::floor(-offsetX / cellSize));
    for (int k = kStart; ; k++) {
        int x = static_cast<int>(std::floor(k * cellSize + offsetX));
        if (x >= width) break;
        if (x >= 0) SDL_RenderDrawLine(renderer, x, 0, x, height);
    }
    int mStart = static_cast<int>(std::floor(-offsetY / cellSize));
    for (int m = mStart; ; m++) {
        int y = static_cast<int>(std::floor(m * cellSize + offsetY));
        if (y >= height) break;
        if (y >= 0) SDL_RenderDrawLine(renderer, 0, y, width, y);
    }

    SDL_SetRenderDrawColor(renderer, prevR, prevG, prevB, prevA);
}
