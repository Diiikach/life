#pragma once

#include <vector>

#include "Canvas.h"
#include "Unit.h"

class Field {
    private:
        Canvas* canvas;
        std::vector<std::vector<Unit>> units;

    public:
        Field(Canvas* canvas);
        void lowScale();
        void addSacle();
        void draw();
};