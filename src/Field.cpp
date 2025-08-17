#include <vector>
#include <iostream>
#include <random>
#include "Field.h"
#include "Unit.h"
#include "Params.h"
#include "Canvas.h"
#include "Logger.h"

std::mt19937 rng;

Field::Field(Canvas* canvas) {
    debugLog << "Creating Field";
    this->canvas = canvas;
    this->units.push_back({});
    // filling of the field
    uint32_t yLevel = 0, xLevel = 0;
    do {
        units.push_back({});
        xLevel = 0;
        do {
            this->units.back().push_back(Unit(xLevel, yLevel, DEFAULT_RED, DEFAULT_GREEN, DEFAULT_BLUE, canvas));
            if (rng() % 2 == 0) {
                this->units.back().back().revive();
            }
            xLevel += RECT_SIZE;
            debugLog << (this->units.back().back().intersectsCanvasRight());
        } while (!this->units.back().back().intersectsCanvasRight());
        yLevel += RECT_SIZE;
    } while (!this->units.back().back().intersectsCanvasBottom());
}

void Field::draw() {
    for (auto unitSeq : this->units) {
        for (auto unit : unitSeq) {
            if (unit.isAlive()) {
                unit.draw();
            }
        }
    }
}