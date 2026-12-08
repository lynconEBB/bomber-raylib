#include "grid.h"
#include "raylib.h"

int32_t grid_cell_to_px(int16_t cell)
{
    return (int32_t)cell * TILE_SIZE;
}

int32_t grid_cell_center_px(int16_t cell)
{
    return grid_cell_to_px(cell) + TILE_SIZE / 2;
}

int16_t grid_px_to_cell(int32_t px)
{
    return (int16_t)(px / TILE_SIZE);
}

Rectangle grid_cell_to_rec(GridPos cell) {
    return (Rectangle) {
        .x = grid_cell_to_px(cell.x),
        .y = grid_cell_to_px(cell.y),
        .width = TILE_SIZE,
        .height = TILE_SIZE
    };
}
