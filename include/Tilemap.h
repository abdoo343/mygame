#pragma once
#include "raylib.h"
#include <vector>
#include <string>

// A single cell in the grid.
enum class TileType {
    EMPTY = 0,
    SOLID,
    SPIKE,   // hazard tile (non-blocking; contact damage is a Backlog hook)
    DOOR     // area-transition marker (non-blocking; transitions are Backlog)
};

// Grid-based level. Loaded from a plain-text file where:
//   '#' = solid tile          '^' = spike hazard
//   '.' = empty               'D' = door (area transition)
//   'P' = player spawn  (cell itself becomes empty)
//   'E' = enemy spawn   (cell itself becomes empty)
//   'C' = checkpoint    (cell itself becomes empty)
//   'B' = boss spawn    (cell itself becomes empty; at most one per map)
struct Tilemap {
    int   width    = 0;        // in tiles
    int   height   = 0;        // in tiles
    float tileSize = 40.0f;    // pixels per tile

    std::vector<TileType> tiles;          // row-major, size = width*height
    Vector2               playerSpawn = {120.0f, 120.0f};
    std::vector<Vector2>  enemySpawns;     // resting top-left of ground below 'E'
    std::vector<Vector2>  checkpoints;     // {pixelX, groundTopY} of ground below 'C'
    std::vector<Vector2>  doors;           // top-left pixel of each 'D' tile (drawn as portals)
    Vector2               bossSpawn   = {0.0f, 0.0f};   // {pixelX, groundTopY} below 'B'
    bool                  hasBoss     = false;          // true if this map placed a 'B'

    // --- Queries ---
    TileType  at(int tx, int ty) const;
    bool      isSolid(int tx, int ty) const;
    bool      isSpike(int tx, int ty) const { return at(tx, ty) == TileType::SPIKE; }
    bool      isDoor (int tx, int ty) const { return at(tx, ty) == TileType::DOOR;  }
    Rectangle tileRect(int tx, int ty) const;

    // True if a world-space rect overlaps any tile of the given type. Used for
    // non-blocking interactions: spike contact damage and door entry.
    bool      overlapsType(Rectangle r, TileType type) const;
    bool      overlapsSpike(Rectangle r) const { return overlapsType(r, TileType::SPIKE); }
    bool      overlapsDoor (Rectangle r) const { return overlapsType(r, TileType::DOOR);  }

    float pixelWidth()  const { return width  * tileSize; }
    float pixelHeight() const { return height * tileSize; }

    // --- Loading ---
    bool loadFromFile(const std::string& path);
    void loadDefault();        // flat fallback level if the file is missing

    // --- Rendering (only tiles inside the camera view are drawn) ---
    void draw(Color fill, Color edge, Vector2 camTarget,
              int screenW, int screenH) const;
};
