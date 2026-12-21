#include "grid.h"
#include "raylib.h"
#include <stdint.h>

Vector2 grid_cell_to_px(Vector2Int cell) 
{
    return (Vector2){
        .x = (float) cell.x * TILE_SIZE,
        .y = (float) cell.y * TILE_SIZE,
    };
}

Vector2 grid_cell_to_px_center(Vector2Int cell)
{
    return (Vector2){
        .x = (float) (cell.x * TILE_SIZE + (TILE_SIZE / 2)),
        .y = (float) (cell.y * TILE_SIZE + (TILE_SIZE / 2)),
    };
}

Vector2Int grid_px_to_cell(Vector2 px)
{
    return (Vector2Int) {
        .x = (int32_t) (px.x / TILE_SIZE),
        .y = (int32_t) (px.y / TILE_SIZE)
    };
}

Vector2 grid_px_to_cell_px(Vector2 px)
{
    Vector2Int cell = grid_px_to_cell(px);
    return grid_cell_to_px(cell);
}

Vector2 grid_px_to_center_px(Vector2 px)
{
    Vector2Int cell = grid_px_to_cell(px);
    return grid_cell_to_px_center(cell);
}


Rectangle grid_cell_to_rect(Vector2Int cell)
{
    return (Rectangle) {
        .x = cell.x * TILE_SIZE,
        .y = cell.y * TILE_SIZE,
        .width = TILE_SIZE,
        .height = TILE_SIZE
    };
}

Rectangle grid_px_to_cell_rect(Vector2 px)
{
    return (Rectangle) {
        .x = ((int32_t)(px.x / TILE_SIZE)) * TILE_SIZE,
        .y = ((int32_t)(px.y / TILE_SIZE)) * TILE_SIZE,
        .width = TILE_SIZE,
        .height = TILE_SIZE
    };
}

Vector2Int Vector2IntAdd(Vector2Int v1, Vector2Int v2)
{
    Vector2Int result = { v1.x + v2.x, v1.y + v2.y };
    return result;
}
