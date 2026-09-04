#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>
#include "Field.h"
#include "Params.h"
#include "Canvas.h"
#include "Logger.h"

namespace {
    SDL_Color lerpColor(SDL_Color a, SDL_Color b, float t) {
        return SDL_Color{
            static_cast<Uint8>(a.r + (b.r - a.r) * t),
            static_cast<Uint8>(a.g + (b.g - a.g) * t),
            static_cast<Uint8>(a.b + (b.b - a.b) * t),
            255
        };
    }

    struct Pattern {
        std::vector<std::string> rows;
    };

    const Pattern& gliderPattern() {
        static const Pattern p{{
            ".X.",
            "..X",
            "XXX"
        }};
        return p;
    }

    const Pattern& blinkerPattern() {
        static const Pattern p{{"XXX"}};
        return p;
    }

    const Pattern& pulsarPattern() {
        static const Pattern p{{
            "..XXX...XXX..",
            ".............",
            "X....X.X....X",
            "X....X.X....X",
            "X....X.X....X",
            "..XXX...XXX..",
            ".............",
            "..XXX...XXX..",
            "X....X.X....X",
            "X....X.X....X",
            "X....X.X....X",
            ".............",
            "..XXX...XXX.."
        }};
        return p;
    }

    const Pattern& gosperGunPattern() {
        static const Pattern p{{
            "........................O...........",
            "......................O.O...........",
            "............OO......OO............OO",
            "...........O...O....OO............OO",
            "OO........O.....O...OO..............",
            "OO........O...O.OO....O.O...........",
            "..........O.....O.......O...........",
            "...........O...O....................",
            "............OO......................."
        }};
        return p;
    }
}

Field::Field(Canvas* canvas) : canvas(canvas) {
    debugLog << "Creating Field";
    paddedRows = static_cast<int>(WORLD_ROWS) + 2;
    paddedCols = static_cast<int>(WORLD_COLS) + 2;
    size_t total = static_cast<size_t>(paddedRows) * static_cast<size_t>(paddedCols);
    current.assign(total, 0);
    next.assign(total, 0);

    bucketRows = std::max(1, static_cast<int>(WORLD_ROWS) / MINIMAP_SIZE);
    bucketCols = std::max(1, static_cast<int>(WORLD_COLS) / MINIMAP_SIZE);
    minimapCounts.assign(static_cast<size_t>(MINIMAP_SIZE) * MINIMAP_SIZE, 0);
    lastMinimapRefresh = 0;

    // Age heatmap: freshly-born cells are bright/cool, long-lived cells
    // shift warm, so stable structures stand out from newly-born noise.
    const SDL_Color stops[4] = {
        {255, 255, 240, 255}, // just born
        {255, 214, 70, 255},
        {255, 130, 40, 255},
        {200, 30, 30, 255}    // long-lived
    };
    for (int i = 0; i < VISUAL_AGE_CAP; i++) {
        float t = VISUAL_AGE_CAP > 1 ? static_cast<float>(i) / (VISUAL_AGE_CAP - 1) : 0.0f;
        float segF = t * 3.0f;
        int seg = std::min(2, static_cast<int>(segF));
        float localT = segF - seg;
        ageColors[i] = lerpColor(stops[seg], stops[seg + 1], localT);
    }

    zoom = 1.0f;
    int worldPixelW = static_cast<int>(WORLD_COLS * RECT_SIZE);
    int worldPixelH = static_cast<int>(WORLD_ROWS * RECT_SIZE);
    cameraX = std::max(0, (worldPixelW - canvas->getWidth()) / 2);
    cameraY = std::max(0, (worldPixelH - canvas->getHeight()) / 2);
}

void Field::clampCamera() {
    double worldPixelW = static_cast<double>(WORLD_COLS) * RECT_SIZE;
    double worldPixelH = static_cast<double>(WORLD_ROWS) * RECT_SIZE;
    double maxCameraX = std::max(0.0, worldPixelW - canvas->getWidth() / static_cast<double>(zoom));
    double maxCameraY = std::max(0.0, worldPixelH - canvas->getHeight() / static_cast<double>(zoom));
    cameraX = static_cast<int>(std::clamp(static_cast<double>(cameraX), 0.0, maxCameraX));
    cameraY = static_cast<int>(std::clamp(static_cast<double>(cameraY), 0.0, maxCameraY));
}

int Field::game() {
    static const int dx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    static const int dy[8] = {0, 1, -1, 1, -1, -1, 1, 0};

    int population = 0;
    const int rows = static_cast<int>(WORLD_ROWS);
    const int cols = static_cast<int>(WORLD_COLS);
    for (int r = 1; r <= rows; r++) {
        size_t base = static_cast<size_t>(r) * paddedCols;
        for (int c = 1; c <= cols; c++) {
            int cnt = 0;
            for (int p = 0; p < 8; p++) {
                cnt += (current[static_cast<size_t>(r + dx[p]) * paddedCols + (c + dy[p])] != 0);
            }
            uint8_t curAge = current[base + c];
            bool alive = curAge != 0;
            bool willLive = (alive && (cnt == 2 || cnt == 3)) || (!alive && cnt == 3);
            next[base + c] = willLive ? static_cast<uint8_t>(std::min(255, curAge + 1)) : 0;
            population += willLive;
        }
    }
    std::swap(current, next);
    return population;
}

void Field::refreshMinimap() {
    // Bucket-major sweep: sum contiguous runs of `bucketCols` bytes into a
    // local accumulator instead of scattering increments row-by-row across
    // the whole minimapCounts array - the latter defeats auto-vectorization
    // and was ~40x slower in practice for a 4096x4096 world.
    std::fill(minimapCounts.begin(), minimapCounts.end(), 0);
    const int rows = static_cast<int>(WORLD_ROWS);
    const int cols = static_cast<int>(WORLD_COLS);
    for (int by = 0; by < MINIMAP_SIZE; by++) {
        int rStart = 1 + by * bucketRows;
        int rEnd = std::min(rows, rStart + bucketRows - 1);
        if (rStart > rows) break;
        size_t rowOff = static_cast<size_t>(by) * MINIMAP_SIZE;
        for (int bx = 0; bx < MINIMAP_SIZE; bx++) {
            int cStart = 1 + bx * bucketCols;
            int cEnd = std::min(cols, cStart + bucketCols - 1);
            if (cStart > cols) break;
            int sum = 0;
            for (int r = rStart; r <= rEnd; r++) {
                size_t base = static_cast<size_t>(r) * paddedCols;
                for (int c = cStart; c <= cEnd; c++) {
                    sum += current[base + c] != 0;
                }
            }
            minimapCounts[rowOff + bx] = static_cast<uint16_t>(sum);
        }
    }
}

void Field::drawMinimap() {
    int panelX = canvas->getWidth() - MINIMAP_SIZE - MINIMAP_MARGIN;
    int panelY = MINIMAP_MARGIN;

    std::vector<SDL_Rect> bg{SDL_Rect{panelX - 2, panelY - 2, MINIMAP_SIZE + 4, MINIMAP_SIZE + 4}};
    canvas->renderRects(bg, SDL_Color{8, 9, 14, 255});

    static constexpr int LEVELS = 6;
    std::array<std::vector<SDL_Rect>, LEVELS> levelRects;
    int bucketArea = std::max(1, bucketRows * bucketCols);
    for (int by = 0; by < MINIMAP_SIZE; by++) {
        for (int bx = 0; bx < MINIMAP_SIZE; bx++) {
            uint16_t count = minimapCounts[by * MINIMAP_SIZE + bx];
            if (!count) continue;
            float density = std::min(1.0f, static_cast<float>(count) / (bucketArea * 0.15f));
            int level = std::min(LEVELS - 1, static_cast<int>(density * LEVELS));
            levelRects[level].push_back(SDL_Rect{panelX + bx, panelY + by, 1, 1});
        }
    }
    for (int i = 0; i < LEVELS; i++) {
        if (levelRects[i].empty()) continue;
        float t = static_cast<float>(i + 1) / LEVELS;
        SDL_Color c{
            static_cast<Uint8>(60 + t * 195),
            static_cast<Uint8>(80 + t * 175),
            static_cast<Uint8>(110 + t * 145),
            255
        };
        canvas->renderRects(levelRects[i], c);
    }

    double worldPixelW = static_cast<double>(WORLD_COLS) * RECT_SIZE;
    double worldPixelH = static_cast<double>(WORLD_ROWS) * RECT_SIZE;
    int vx = panelX + static_cast<int>(cameraX * MINIMAP_SIZE / worldPixelW);
    int vy = panelY + static_cast<int>(cameraY * MINIMAP_SIZE / worldPixelH);
    int vw = std::max(1, static_cast<int>((canvas->getWidth() / static_cast<double>(zoom)) * MINIMAP_SIZE / worldPixelW));
    int vh = std::max(1, static_cast<int>((canvas->getHeight() / static_cast<double>(zoom)) * MINIMAP_SIZE / worldPixelH));
    canvas->renderRectOutline(SDL_Rect{vx, vy, vw, vh}, SDL_Color{255, 220, 90, 255});
    canvas->renderRectOutline(SDL_Rect{panelX - 2, panelY - 2, MINIMAP_SIZE + 4, MINIMAP_SIZE + 4},
                               SDL_Color{60, 64, 80, 255});
}

void Field::drawCoords() {
    int cellX = cameraX / static_cast<int>(RECT_SIZE);
    int cellY = cameraY / static_cast<int>(RECT_SIZE);
    int zoomPct = static_cast<int>(std::round(zoom * 100));
    std::string text = "X: " + std::to_string(cellX) + "  Y: " + std::to_string(cellY) +
                        "  Zoom: " + std::to_string(zoomPct) + "%";
    int panelX = canvas->getWidth() - MINIMAP_SIZE - MINIMAP_MARGIN;
    int textY = MINIMAP_MARGIN + MINIMAP_SIZE + 6;
    canvas->drawText(text, panelX, textY, SDL_Color{220, 220, 230, 255});
}

void Field::draw() {
    double cellSize = static_cast<double>(RECT_SIZE) * zoom;
    double offsetX = -cameraX * static_cast<double>(zoom);
    double offsetY = -cameraY * static_cast<double>(zoom);

    if (cellSize >= 3.0) {
        SDL_Color gridColor{28, 30, 42, 255};
        canvas->renderGrid(cellSize, offsetX, offsetY, gridColor);
    }

    int colStart = std::max(0, static_cast<int>(std::floor(cameraX / static_cast<double>(RECT_SIZE))));
    int rowStart = std::max(0, static_cast<int>(std::floor(cameraY / static_cast<double>(RECT_SIZE))));
    int colEnd = std::min(static_cast<int>(WORLD_COLS) - 1,
                           static_cast<int>(std::floor((cameraX + canvas->getWidth() / zoom) / RECT_SIZE)));
    int rowEnd = std::min(static_cast<int>(WORLD_ROWS) - 1,
                           static_cast<int>(std::floor((cameraY + canvas->getHeight() / zoom) / RECT_SIZE)));

    std::array<std::vector<SDL_Rect>, VISUAL_AGE_CAP> buckets;
    for (int r = rowStart; r <= rowEnd; r++) {
        int y0 = static_cast<int>(std::floor(r * cellSize + offsetY));
        int y1 = static_cast<int>(std::floor((r + 1) * cellSize + offsetY));
        for (int c = colStart; c <= colEnd; c++) {
            size_t idx = static_cast<size_t>(r + 1) * paddedCols + (c + 1);
            uint8_t cellAge = current[idx];
            if (!cellAge) continue;
            int x0 = static_cast<int>(std::floor(c * cellSize + offsetX));
            int x1 = static_cast<int>(std::floor((c + 1) * cellSize + offsetX));
            int bucket = std::min<int>(cellAge - 1, VISUAL_AGE_CAP - 1);
            buckets[bucket].push_back(SDL_Rect{x0, y0, std::max(1, x1 - x0), std::max(1, y1 - y0)});
        }
    }
    for (int i = 0; i < VISUAL_AGE_CAP; i++) {
        if (!buckets[i].empty()) canvas->renderRects(buckets[i], ageColors[i]);
    }

    Uint32 now = SDL_GetTicks();
    if (now - lastMinimapRefresh >= MINIMAP_REFRESH_MS) {
        refreshMinimap();
        lastMinimapRefresh = now;
    }
    drawMinimap();
    drawCoords();
}

void Field::paintRect(int screenX, int screenY, bool erase) {
    int worldX = cameraX + static_cast<int>(screenX / zoom);
    int worldY = cameraY + static_cast<int>(screenY / zoom);
    int c = worldX / static_cast<int>(RECT_SIZE);
    int r = worldY / static_cast<int>(RECT_SIZE);
    if (c < 0 || c >= static_cast<int>(WORLD_COLS) || r < 0 || r >= static_cast<int>(WORLD_ROWS)) return;
    size_t idx = static_cast<size_t>(r + 1) * paddedCols + (c + 1);
    current[idx] = erase ? 0 : 1;
}

void Field::placePattern(int screenX, int screenY, int patternId) {
    const Pattern* p = nullptr;
    switch (patternId) {
        case 0: p = &gliderPattern(); break;
        case 1: p = &blinkerPattern(); break;
        case 2: p = &pulsarPattern(); break;
        case 3: p = &gosperGunPattern(); break;
        default: return;
    }

    int worldX = cameraX + static_cast<int>(screenX / zoom);
    int worldY = cameraY + static_cast<int>(screenY / zoom);
    int anchorCol = worldX / static_cast<int>(RECT_SIZE);
    int anchorRow = worldY / static_cast<int>(RECT_SIZE);

    int rowsN = static_cast<int>(p->rows.size());
    int colsN = rowsN ? static_cast<int>(p->rows[0].size()) : 0;
    int startCol = anchorCol - colsN / 2;
    int startRow = anchorRow - rowsN / 2;

    for (int ry = 0; ry < rowsN; ry++) {
        for (int rx = 0; rx < colsN; rx++) {
            char ch = p->rows[ry][rx];
            if (ch != 'X' && ch != 'O') continue;
            int c = startCol + rx;
            int r = startRow + ry;
            if (c < 0 || c >= static_cast<int>(WORLD_COLS) || r < 0 || r >= static_cast<int>(WORLD_ROWS)) continue;
            size_t idx = static_cast<size_t>(r + 1) * paddedCols + (c + 1);
            current[idx] = 1;
        }
    }
}

void Field::panCamera(int dxrel, int dyrel) {
    cameraX -= static_cast<int>(dxrel / zoom);
    cameraY -= static_cast<int>(dyrel / zoom);
    clampCamera();
}

void Field::zoomAt(int screenX, int screenY, int wheelDir) {
    if (wheelDir == 0) return;

    // Keep the world point currently under the cursor fixed on screen while
    // the zoom level changes, so scrolling zooms toward the cursor.
    double worldXAtCursor = cameraX + screenX / static_cast<double>(zoom);
    double worldYAtCursor = cameraY + screenY / static_cast<double>(zoom);

    float factor = wheelDir > 0 ? ZOOM_STEP : (1.0f / ZOOM_STEP);
    zoom = std::clamp(zoom * factor, ZOOM_MIN, ZOOM_MAX);

    cameraX = static_cast<int>(worldXAtCursor - screenX / static_cast<double>(zoom));
    cameraY = static_cast<int>(worldYAtCursor - screenY / static_cast<double>(zoom));
    clampCamera();
}
