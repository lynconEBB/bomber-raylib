#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "grid.h"
#include "raylib.h"

#define TILEMAP_MAX_SPAWNS 8

typedef enum : uint8_t {
    TILE_FLOOR,
    TILE_HARD,
    TILE_SOFT,
    TILE_MAX
} TileType;

typedef struct {
    int16_t width, height;
    TileType tiles[GRID_MAX_H][GRID_MAX_W];
    int16_t spawn_count;
    Vector2Int spawns[TILEMAP_MAX_SPAWNS];
} Tilemap;

// Returns a zeroed (empty) Tilemap on error.
Tilemap tilemap_from_text(const char *text);

bool tilemap_in_bounds(const Tilemap *tilemap, Vector2Int cell);
bool tilemap_px_in_bounds(const Tilemap *tilemap, Vector2 pos);

// Out of bounds returns TILE_HARD.
TileType tilemap_get(const Tilemap *tilemap, Vector2Int cell);
TileType tilemap_px_get(const Tilemap *tilemap, Vector2 pos);

// Hard and soft blocks; out of bounds is solid.
bool tilemap_is_solid(const Tilemap *tilemap, Vector2Int cell);
bool tilemap_px_is_solid(const Tilemap *tilemap, Vector2 pos);

void tilemap_draw(const Tilemap *tilemap);

bool tilemap_is_circle_colliding_cell(const Tilemap* tilemap, Vector2 pos, float radius, Vector2Int cell);
