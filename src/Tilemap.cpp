#include "Tilemap.h"
#include <fstream>
#include <cmath>
#include <algorithm>

TileType Tilemap::at(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height)
        return TileType::EMPTY;
    return tiles[(size_t)ty * width + tx];
}

bool Tilemap::isSolid(int tx, int ty) const {
    return at(tx, ty) == TileType::SOLID;
}

Rectangle Tilemap::tileRect(int tx, int ty) const {
    return { tx * tileSize, ty * tileSize, tileSize, tileSize };
}

bool Tilemap::loadFromFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return false;

    std::vector<std::string> rows;
    std::string line;
    size_t maxW = 0;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();  // strip CRLF
        if (line.empty()) continue;
        maxW = std::max(maxW, line.size());
        rows.push_back(line);
    }
    if (rows.empty()) return false;

    width  = (int)maxW;
    height = (int)rows.size();
    tiles.assign((size_t)width * height, TileType::EMPTY);
    enemySpawns.clear();

    for (int y = 0; y < height; y++) {
        const std::string& r = rows[y];
        for (int x = 0; x < (int)r.size(); x++) {
            switch (r[x]) {
                case '#':
                    tiles[(size_t)y * width + x] = TileType::SOLID;
                    break;
                case 'P':
                    playerSpawn = { x * tileSize, y * tileSize };
                    break;
                case 'E':
                    // Store tile column + row now; resting Y is resolved in the
                    // second pass once the whole grid is built.
                    enemySpawns.push_back({ (float)x, (float)y });
                    break;
                default: break;  // '.' or anything else stays EMPTY
            }
        }
    }

    // Second pass: resolve each enemy spawn's resting Y now that the grid exists.
    // enemySpawns currently hold {tileX, tileY}; convert to {pixelX, groundTopY}.
    for (Vector2& e : enemySpawns) {
        int tx = (int)e.x;
        int startTy = (int)e.y;
        float groundTop = pixelHeight();    // default: bottom of map
        for (int ty = startTy; ty < height; ty++) {
            if (isSolid(tx, ty)) { groundTop = ty * tileSize; break; }
        }
        e.x = tx * tileSize;
        e.y = groundTop;                    // top of the solid tile under 'E'
    }

    return true;
}

void Tilemap::loadDefault() {
    width = 50; height = 18; tileSize = 40.0f;
    tiles.assign((size_t)width * height, TileType::EMPTY);
    for (int x = 0; x < width; x++)
        for (int y = 15; y < height; y++)
            tiles[(size_t)y * width + x] = TileType::SOLID;
    playerSpawn = { 120.0f, 480.0f };
    enemySpawns = { { 1000.0f, 15 * tileSize } };
}

void Tilemap::draw(Color fill, Color edge, Vector2 camTarget,
                   int screenW, int screenH) const {
    // Visible world bounds (assumes camera zoom == 1.0)
    float halfW = screenW * 0.5f;
    float halfH = screenH * 0.5f;
    int minX = (int)std::floor((camTarget.x - halfW) / tileSize) - 1;
    int maxX = (int)std::floor((camTarget.x + halfW) / tileSize) + 1;
    int minY = (int)std::floor((camTarget.y - halfH) / tileSize) - 1;
    int maxY = (int)std::floor((camTarget.y + halfH) / tileSize) + 1;

    if (minX < 0) minX = 0;
    if (minY < 0) minY = 0;
    if (maxX > width  - 1) maxX = width  - 1;
    if (maxY > height - 1) maxY = height - 1;

    for (int ty = minY; ty <= maxY; ty++) {
        for (int tx = minX; tx <= maxX; tx++) {
            if (!isSolid(tx, ty)) continue;
            Rectangle r = tileRect(tx, ty);
            DrawRectangleRec(r, fill);
            // Edge highlight only on faces exposed to empty space (cleaner look)
            if (!isSolid(tx, ty - 1))
                DrawRectangle((int)r.x, (int)r.y, (int)tileSize, 3, edge);
        }
    }
}
