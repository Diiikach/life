#pragma once

#include <memory>
#include <map>

#include "Canvas.h"
#include "Params.h"

enum statements {
    DEAD,
    LIVE,
    DEAD_DEAD,
    DEAD_LIVE,
    LIVE_DEAD,
    LIVE_LIVE,
};

class Unit {
    private:
        Canvas* canvas;
        int x;
        int y;
        statements alive;
        uint32_t colorR;
        uint32_t colorG;
        uint32_t colorB;

    public:
        Unit(int x, int y, uint32_t colorR, uint32_t colorB, uint32_t colorG, Canvas* canvas);
        ~Unit() = default;
        void draw() const;
        void kill();
        void revive();
        void claim();
        bool isOldLife();
        bool isOldDeath();
        bool intersectsCanvasBottom() const;
        bool intersectsCanvasRight() const;
        bool isAlive() const;
};
