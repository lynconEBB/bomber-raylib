#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "grid.h"

#define FIRE_TICKS 25

typedef enum : uint8_t {
    FIRE_DIR_NONE = 0,
    FIRE_DIR_UP = 1 << 0,
    FIRE_DIR_DOWN = 1 << 1,
    FIRE_DIR_LEFT = 1 << 2,
    FIRE_DIR_RIGHT = 1 << 3,
} FireDir;

typedef struct FireCell {
    uint8_t dirs; 
    uint8_t timer;
} FireCell;

typedef struct FireGrid {
    int16_t width, height;
    FireCell cells[GRID_MAX_H][GRID_MAX_W];
} FireGrid;


void fire_ignite_at(FireGrid* fire_grid, Vector2Int cell);

bool fire_is_burning_cell(const FireGrid* fire_grid, Vector2Int cell);

bool fire_is_burning_circle(const FireGrid* fire_grid, Vector2 pos, float radius);

void fire_tick(FireGrid* fire_grid);

void fire_draw(const FireGrid* fire_grid);

