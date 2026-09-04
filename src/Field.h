#pragma once

#include <vector>
#include <array>
#include <cstdint>

#include "Canvas.h"

class Field {
    private:
        static constexpr int VISUAL_AGE_CAP = 24; // generations to reach the hottest color
        static constexpr int MINIMAP_SIZE = 128;  // buckets per side, also on-screen px (1:1)
        static constexpr int MINIMAP_MARGIN = 10;
        static constexpr Uint32 MINIMAP_REFRESH_MS = 500;
        static constexpr float ZOOM_MIN = 0.1f;
        static constexpr float ZOOM_MAX = 6.0f;
        static constexpr float ZOOM_STEP = 1.15f; // multiplier applied per wheel tick

        Canvas* canvas;
        // 0 = dead, 1..255 = generations continuously alive (also drives the age heatmap)
        std::vector<uint8_t> current;
        std::vector<uint8_t> next;
        std::array<SDL_Color, VISUAL_AGE_CAP> ageColors;
        std::vector<uint16_t> minimapCounts; // alive-cell count per minimap bucket
        int bucketRows;
        int bucketCols;
        Uint32 lastMinimapRefresh;
        int paddedRows;
        int paddedCols;
        int cameraX; // world-pixel X shown at the screen's top-left corner
        int cameraY; // world-pixel Y shown at the screen's top-left corner
        float zoom;  // screen pixels per world pixel; 1.0 = one cell is RECT_SIZE px

        void refreshMinimap();
        void drawMinimap();
        void drawCoords();
        void clampCamera();

    public:
        explicit Field(Canvas* canvas);
        int game();
        void draw();
        void paintRect(int screenX, int screenY, bool erase);
        void panCamera(int dxrel, int dyrel);
        void zoomAt(int screenX, int screenY, int wheelDir);
        // patternId: 0 = glider, 1 = blinker, 2 = pulsar, 3 = Gosper glider gun
        void placePattern(int screenX, int screenY, int patternId);
};
