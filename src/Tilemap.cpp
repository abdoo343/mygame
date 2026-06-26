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

bool Tilemap::overlapsType(Rectangle r, TileType type) const {
    // Scan only the tiles the rect actually covers (cheap, bounded by its size).
    int minTx = (int)std::floor(r.x / tileSize);
    int maxTx = (int)std::floor((r.x + r.width)  / tileSize);
    int minTy = (int)std::floor(r.y / tileSize);
    int maxTy = (int)std::floor((r.y + r.height) / tileSize);
    for (int ty = minTy; ty <= maxTy; ty++)
        for (int tx = minTx; tx <= maxTx; tx++)
            if (at(tx, ty) == type) return true;
    return false;
}

bool Tilemap::loadFromFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return false;

    std::vector<std::string> rows;
    std::string line;
    size_t maxW = 0;
    while (std::getline(f, line)) {
        // Strip any trailing whitespace (CRLF on Windows files, stray spaces).
        // Trailing blanks would otherwise inflate the map width with phantom
        // empty columns, so drop them before measuring the row.
        while (!line.empty() &&
               (line.back() == '\r' || line.back() == '\n' ||
                line.back() == ' '  || line.back() == '\t'))
            line.pop_back();
        if (line.empty()) continue;  // skip blank / whitespace-only lines
        maxW = std::max(maxW, line.size());
        rows.push_back(line);
    }
    if (rows.empty()) return false;

    width  = (int)maxW;
    height = (int)rows.size();
    tiles.assign((size_t)width * height, TileType::EMPTY);
    enemySpawns.clear();
    checkpoints.clear();
    doors.clear();
    hasBoss = false;

    for (int y = 0; y < height; y++) {
        const std::string& r = rows[y];
        for (int x = 0; x < (int)r.size(); x++) {
            switch (r[x]) {
                case '#':
                    tiles[(size_t)y * width + x] = TileType::SOLID;
                    break;
                case '^':
                    tiles[(size_t)y * width + x] = TileType::SPIKE;
                    break;
                case 'D':
                    tiles[(size_t)y * width + x] = TileType::DOOR;
                    doors.push_back({ x * tileSize, y * tileSize });   // for portal rendering
                    break;
                case 'P':
                    playerSpawn = { x * tileSize, y * tileSize };
                    break;
                case 'E':
                    // Store tile column + row now; resting Y is resolved in the
                    // second pass once the whole grid is built.
                    enemySpawns.push_back({ (float)x, (float)y });
                    break;
                case 'C':
                    // Checkpoint marker. Like 'E', the cell stays EMPTY and its
                    // resting Y is resolved in the second pass below.
                    checkpoints.push_back({ (float)x, (float)y });
                    break;
                case 'B':
                    // Boss spawn (at most one). Like 'E'/'C', the cell stays EMPTY
                    // and its resting Y is resolved in the second pass below. A
                    // later 'B' on the same map simply overwrites the earlier one.
                    bossSpawn = { (float)x, (float)y };
                    hasBoss   = true;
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
        // Fallback if nothing solid is below: rest on the authored row instead
        // of dropping to the map floor, so a mis-authored 'E' stays in place.
        float groundTop = startTy * tileSize;
        for (int ty = startTy; ty < height; ty++) {
            if (isSolid(tx, ty)) { groundTop = ty * tileSize; break; }
        }
        e.x = tx * tileSize;
        e.y = groundTop;                    // top of the solid tile under 'E'
    }

    // Resolve each checkpoint's resting Y the same way as enemy spawns:
    // {tileX, tileY} -> {pixelX, groundTopY} of the first solid tile below.
    for (Vector2& c : checkpoints) {
        int tx = (int)c.x;
        int startTy = (int)c.y;
        float groundTop = startTy * tileSize;
        for (int ty = startTy; ty < height; ty++) {
            if (isSolid(tx, ty)) { groundTop = ty * tileSize; break; }
        }
        c.x = tx * tileSize;
        c.y = groundTop;
    }

    // Resolve the boss spawn's resting Y the same way (only if a 'B' was placed).
    // bossSpawn currently holds {tileX, tileY}; convert to {pixelX, groundTopY}.
    if (hasBoss) {
        int tx = (int)bossSpawn.x;
        int startTy = (int)bossSpawn.y;
        float groundTop = startTy * tileSize;
        for (int ty = startTy; ty < height; ty++) {
            if (isSolid(tx, ty)) { groundTop = ty * tileSize; break; }
        }
        bossSpawn.x = tx * tileSize;
        bossSpawn.y = groundTop;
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
    hasBoss     = false;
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

    const int   ts = (int)tileSize;
    const int   t  = 3;             // highlight thickness in pixels
    for (int ty = minY; ty <= maxY; ty++) {
        for (int tx = minX; tx <= maxX; tx++) {
            TileType tt = at(tx, ty);
            if (tt == TileType::EMPTY) continue;
            Rectangle r = tileRect(tx, ty);
            int rx = (int)r.x, ry = (int)r.y;

            if (tt == TileType::SOLID) {
                DrawRectangleRec(r, fill);
                // Highlight only the faces exposed to empty space, one thin strip
                // each, so a solid mass shows a clean outline (cheap: at most four
                // DrawRectangle calls per tile, skipped where a neighbour is solid).
                if (!isSolid(tx, ty - 1)) DrawRectangle(rx,          ry,          ts, t,  edge);  // top
                if (!isSolid(tx, ty + 1)) DrawRectangle(rx,          ry + ts - t, ts, t,  edge);  // bottom
                if (!isSolid(tx - 1, ty)) DrawRectangle(rx,          ry,          t,  ts, edge);  // left
                if (!isSolid(tx + 1, ty)) DrawRectangle(rx + ts - t, ry,          t,  ts, edge);  // right
            }
            else if (tt == TileType::SPIKE) {
                // A row of upward triangles on a dark base.
                DrawRectangle(rx, ry + ts - 6, ts, 6, {40, 40, 48, 255});
                const int   spikes = 4;
                const float sw     = tileSize / spikes;
                for (int s2 = 0; s2 < spikes; s2++) {
                    float x0 = r.x + s2 * sw;
                    Vector2 top = { x0 + sw * 0.5f, r.y + 8.0f };
                    Vector2 bl  = { x0,             r.y + tileSize };
                    Vector2 br  = { x0 + sw,        r.y + tileSize };
                    DrawTriangle(top, bl, br, {150, 150, 165, 255});
                }
            }
            else if (tt == TileType::DOOR) {
                DrawRectangleRec(r, {70, 45, 110, 255});
                DrawRectangleLinesEx(r, 2.0f, {200, 170, 255, 255});
                DrawCircle(rx + ts / 2, ry + ts / 2, 4, {235, 210, 255, 255});  // keyhole glow
            }
        }
    }
}
