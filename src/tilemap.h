#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "grid.h"
#include "atlas.h"
#include "raylib.h"

#define TILEMAP_MAX_SPAWNS 8
#define TILE_BREAKING_TICKS 24

typedef enum : uint8_t {
    TILE_FLOOR,
    TILE_HARD,
    TILE_SOFT,
    TILE_BREAKING,
    TILE_MAX
} TileType;

typedef struct Tile {
    TileType type;
    uint8_t break_timer;
    Sprite sprite;
} Tile;

typedef struct Tilemap {
    int16_t width, height;
    Tile tiles[GRID_MAX_H][GRID_MAX_W];
    int16_t spawn_count;
    Vector2Int spawns[TILEMAP_MAX_SPAWNS];
} Tilemap;

// Returns a zeroed (empty) Tilemap on error.
Tilemap tilemap_from_text(const char *text);

bool tilemap_in_bounds(const Tilemap *tilemap, Vector2Int cell);
bool tilemap_px_in_bounds(const Tilemap *tilemap, Vector2 pos);

TileType tilemap_get_type(const Tilemap *tilemap, Vector2Int cell);
TileType tilemap_px_get_type(const Tilemap *tilemap, Vector2 pos);

bool tilemap_is_solid(const Tilemap *tilemap, Vector2Int cell);
bool tilemap_px_is_solid(const Tilemap *tilemap, Vector2 pos);

void tilemap_break_cell(Tilemap* tilemap, Vector2Int cell);
void tilemap_px_break_cell(Tilemap* tilemap, Vector2 pos);

void tilemap_tick(Tilemap* tilemap);

void tilemap_draw(const Tilemap *tilemap, const Atlas *atlas);

bool tilemap_is_circle_colliding_cell(const Tilemap* tilemap, Vector2 pos, float radius, Vector2Int cell);
