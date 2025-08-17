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
    // filling of the field
    uint32_t yLevel = 0, xLevel = 0;
    do {
        units.push_back({});
        xLevel = 0;
        do {
            this->units.back().push_back(Unit(xLevel, yLevel, DEFAULT_RED, DEFAULT_GREEN, DEFAULT_BLUE, canvas));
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

void Field::toogleRect(int x, int y) {
    if (units[y / RECT_SIZE][x / RECT_SIZE].isAlive()) {
        units[y / RECT_SIZE][x / RECT_SIZE].kill();
    } else {
        units[y / RECT_SIZE][x / RECT_SIZE].revive();
    }
    units[y / RECT_SIZE][x / RECT_SIZE].claim();
}

int Field::game() {
    int population = 0;
    for (int i = 0; i < units.size(); i++) {
        for (int j = 0; j < units.back().size(); j++) {
            int cnt = 0;
            std::vector<int> X = {-1, -1, -1, 0, 0, 1, 1, 1}, Y = {0, 1, -1, 1, -1, -1, 1, 0};
            for (int p = 0; p < 8; p++) {
                int x = X[p], y = Y[p];
                if (i + x >= 0 && i + x < units.size() && j + y >= 0 && j + y < units.back().size()) {
                    cnt += units[i + x][j + y].isOldLife();
                }   
            }
            if ((2 <= cnt && cnt <= 3 && units[i][j].isAlive()) || (cnt == 3)) {
                units[i][j].revive();
                population++;
            } else {
                units[i][j].kill();
            }
        }
    }
    for (int i = 0; i < units.size(); i++) {
        for (int j = 0; j < units.size(); j++) {
            units[i][j].claim();
        }
    }
    return population;
}