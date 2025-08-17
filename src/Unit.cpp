#include "Unit.h"
#include "Canvas.h"
#include "Logger.h"
#include "Params.h"


Unit::Unit(const int x, const int y, const uint32_t colorR, const uint32_t colorG, const uint32_t colorB, Canvas* canvas) {
    this->x = x;
    this->y = y;
    this->colorR = colorR;
    this->colorG = colorG;
    this->colorB = colorB;
    this->alive = DEAD;
    this->canvas = canvas;
}

bool Unit::intersectsCanvasBottom() const {
    debugLog << canvas->getHeight();
    if (y + RECT_SIZE > canvas->getHeight()) {
        return true;
    }
    return false;
}

bool Unit::intersectsCanvasRight() const {
    debugLog << canvas->getWidth();
    debugLog << "got width";
    if (x + RECT_SIZE > canvas->getWidth()) {
        return true;
    }
    return false;
}

bool Unit::isAlive() const {
    return this->alive == LIVE || this->alive == DEAD_LIVE || this->alive == LIVE_LIVE;
}

void Unit::draw() const {
    for (uint32_t i = 0; i < RECT_SIZE; i++) {
        for (uint32_t j = 0; j < RECT_SIZE; j++) {
            canvas->setPixel(x+i, y+j, canvas->createColor(colorR, colorG, colorB, 0));
        }
    }
}

void Unit::revive() {
    if (this->alive == DEAD) {
        this->alive = DEAD_LIVE;
    } else {
        this->alive = LIVE_LIVE;
    }
}

void Unit::kill() {
    if (this->alive == LIVE) {
        this->alive = LIVE_DEAD;
    } else {
        this->alive = DEAD_DEAD;
    }
}

void Unit::claim() {
    if (this->alive == LIVE_DEAD || this->alive == DEAD_DEAD || this->alive == DEAD) {
        this->alive = DEAD;
    } else {
        this->alive = LIVE;
    }
}

bool Unit::isOldLife() {
    return this->alive == LIVE || this->alive == LIVE_DEAD || this->alive == LIVE_LIVE;
}

bool Unit::isOldDeath() {
    return this->alive == DEAD || this->alive == DEAD_DEAD || this->alive == DEAD_LIVE;
}
