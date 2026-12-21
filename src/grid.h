#pragma once

#include <stdint.h>
#include "raylib.h"

#define TILE_SIZE 16

#define GRID_MAX_W 32
#define GRID_MAX_H 32

typedef struct Vector2Int {
    int32_t x, y;
} Vector2Int;

Vector2 grid_cell_to_px(Vector2Int cell);
Vector2 grid_cell_to_px_center(Vector2Int cell);

Vector2Int grid_px_to_cell(Vector2 px);
Vector2 grid_px_to_cell_px(Vector2 px);
Vector2 grid_px_to_center_px(Vector2 px);

Rectangle grid_cell_to_rect(Vector2Int cell);
Rectangle grid_px_to_cell_rect(Vector2 px);

Vector2Int Vector2IntAdd(Vector2Int v1, Vector2Int v2);
