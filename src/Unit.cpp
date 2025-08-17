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
    this->alive = false;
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

bool Unit::isAlive() {
    return this->alive;
}

void Unit::draw() const {
    for (uint32_t i = 0; i < RECT_SIZE; i++) {
        for (uint32_t j = 0; j < RECT_SIZE; j++) {
            canvas->setPixel(x+i, y+j, canvas->createColor(colorR, colorG, colorB, 0));
        }
    }
}

void Unit::revive() {
    this->alive = true;
}

void Unit::kill() {
    this->alive = false;
}
