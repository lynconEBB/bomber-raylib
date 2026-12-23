#include "fire.h"

#include <malloc.h>
#include <math.h>

#include "atlas.h"
#include "raylib.h"

static const uint8_t FIRE_STRENGTH[13] = {
    0, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 0
};

static bool in_bounds(const FireGrid* fire_grid, Vector2Int cell)
{
    return cell.x >= 0 && cell.x < fire_grid->width && cell.y >= 0 && cell.y < fire_grid->height;
}

FireCell fire_get_at(FireGrid* fire_grid, Vector2Int cell)
{
    if (!in_bounds(fire_grid, cell)) 
        return (FireCell){ 0 };

    return fire_grid->cells[cell.y][cell.x];
}

void fire_ignite_at(FireGrid* fire_grid, SpriteId sprite_id, Vector2Int cell)
{
    if (!in_bounds(fire_grid, cell))
        return;

    fire_grid->cells[cell.y][cell.x].timer = FIRE_TICKS;
    fire_grid->cells[cell.y][cell.x].sprite_id = sprite_id;
}

bool fire_is_burning_cell(const FireGrid* fire_grid, Vector2Int cell)
{
    if (!in_bounds(fire_grid, cell))
        return false;

    return fire_grid->cells[cell.y][cell.x].timer > 0;
}

bool fire_is_burning_circle(const FireGrid* fire_grid, Vector2 pos, float radius)
{
    if (fire_grid->width <= 0 || fire_grid->height <= 0 || radius < 0.0f)
        return false;

    int min_x = (int)floorf((pos.x - radius) / TILE_SIZE);
    int max_x = (int)floorf((pos.x + radius) / TILE_SIZE);
    int min_y = (int)floorf((pos.y - radius) / TILE_SIZE);
    int max_y = (int)floorf((pos.y + radius) / TILE_SIZE);

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= fire_grid->width) max_x = fire_grid->width - 1;
    if (max_y >= fire_grid->height) max_y = fire_grid->height - 1;

    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            Vector2Int cell = { x, y };
            if (!fire_is_burning_cell(fire_grid, cell))
                continue;

            if (CheckCollisionCircleRec(pos, radius, grid_cell_to_rect(cell)))
                return true;
        }
    }

    return false;
}

void fire_tick(FireGrid* fire_grid)
{
    for (int16_t y = 0; y < fire_grid->height; y++) {
        for (int16_t x = 0; x < fire_grid->width; x++) {
            if (fire_grid->cells[y][x].timer != 0)
                fire_grid->cells[y][x].timer--;
        }
    }
}

void fire_draw(const FireGrid* fire_grid, const Atlas* atlas)
{
    for (int16_t y = 0; y < fire_grid->height; y++) {
        for (int16_t x = 0; x < fire_grid->width; x++) {
            const FireCell* cell = &fire_grid->cells[y][x];
            if (cell->timer == 0)
                continue;

            int step = (FIRE_TICKS - cell->timer) / 2;
            int frame = FIRE_STRENGTH[step];
            Vector2 center = grid_cell_to_px_center((Vector2Int){ x,y });

            sprite_draw(atlas, cell->sprite_id, frame, center);
        }
    }
}
