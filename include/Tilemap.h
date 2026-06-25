#pragma once
#include "raylib.h"
#include <vector>
#include <string>

// A single cell in the grid. Extend this later (SPIKE, DOOR, LADDER...).
enum class TileType {
    EMPTY = 0,
    SOLID
};

// Grid-based level. Loaded from a plain-text file where:
//   '#' = solid tile
//   '.' = empty
//   'P' = player spawn  (cell itself becomes empty)
//   'E' = enemy spawn   (cell itself becomes empty)
struct Tilemap {
    int   width    = 0;        // in tiles
    int   height   = 0;        // in tiles
    float tileSize = 40.0f;    // pixels per tile

    std::vector<TileType> tiles;          // row-major, size = width*height
    Vector2               playerSpawn = {120.0f, 120.0f};
    std::vector<Vector2>  enemySpawns;     // resting top-left of ground below 'E'

    // --- Queries ---
    TileType  at(int tx, int ty) const;
    bool      isSolid(int tx, int ty) const;
    Rectangle tileRect(int tx, int ty) const;

    float pixelWidth()  const { return width  * tileSize; }
    float pixelHeight() const { return height * tileSize; }

    // --- Loading ---
    bool loadFromFile(const std::string& path);
    void loadDefault();        // flat fallback level if the file is missing

    // --- Rendering (only tiles inside the camera view are drawn) ---
    void draw(Color fill, Color edge, Vector2 camTarget,
              int screenW, int screenH) const;
};
