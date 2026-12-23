#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "atlas.h"
#include "grid.h"

#define FIRE_TICKS 25

typedef struct FireCell {
    SpriteId sprite_id; 
    uint8_t timer;
} FireCell;

typedef struct FireGrid {
    int16_t width, height;
    FireCell cells[GRID_MAX_H][GRID_MAX_W];
} FireGrid;

FireCell fire_get_at(FireGrid* fire_grid, Vector2Int cell);

void fire_ignite_at(FireGrid* fire_grid, SpriteId sprite_id, Vector2Int cell);

bool fire_is_burning_cell(const FireGrid* fire_grid, Vector2Int cell);

bool fire_is_burning_circle(const FireGrid* fire_grid, Vector2 pos, float radius);

void fire_tick(FireGrid* fire_grid);

void fire_draw(const FireGrid* fire_grid, const Atlas* atlas);
