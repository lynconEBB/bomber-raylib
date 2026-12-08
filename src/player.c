#include "player.h"
#include "entity.h"
#include "input.h"
#include "raylib.h"
#include "grid.h"
#include "tilemap.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define PLAYER_START_SPEED 10

Entity player_create(int16_t x, int16_t y)
{
    return (Entity) {
        .kind = ENTITY_PLAYER,
        .x = (int16_t)grid_cell_center_px(x),
        .y = (int16_t)grid_cell_center_px(y)
    };
}

void player_draw(const Entity* entity) 
{
    DrawCircleLinesV((Vector2){ (float)entity->x, (float)entity->y }, PLAYER_BODY_RADIUS, WHITE);
    DrawRectangle(entity->x - 1, entity->y - 1, 2, 2, WHITE);
    DrawRectangleLinesEx(grid_cell_to_rec(entity->dia),2, BLUE);
    DrawRectangleLinesEx(grid_cell_to_rec(entity->front),2, BLUE);
}

static int sign(int value)
{
    return (value > 0) - (value < 0);
}

void player_tick(Entity* entity, Tilemap* tilemap, uint8_t buttons)
{
    int8_t moveX = 0;
    int8_t moveY = 0;
    if (buttons & BUTTON_LEFT)
         moveX -= 1;
    if (buttons & BUTTON_RIGHT)
        moveX += 1;
    if (buttons & BUTTON_UP)
        moveY -= 1;
    if (buttons & BUTTON_DOWN)
        moveY += 1;

    if (moveX == 0 && moveY == 0)
        return;

    int16_t cellX = grid_px_to_cell(entity->x);
    int16_t cellY = grid_px_to_cell(entity->y);
    int32_t cellCenterX = grid_cell_center_px(cellX);
    int32_t cellCenterY = grid_cell_center_px(cellY);

    int32_t diffY = entity->y - cellCenterY ;
    if (diffY == 0)
        diffY = 1;

    GridPos frontCell = {cellX + moveX, cellY};
    bool frontBlocked = tilemap_is_circle_colliding_cell(tilemap, (Vector2){entity->x + moveX, entity->y}, PLAYER_BODY_RADIUS, frontCell);

    if (abs(diffY) > 4) {
    }

    GridPos diagonalCell = {cellX + moveX, cellY + sign(diffY)};
    bool diagonalBlocked = tilemap_is_circle_colliding_cell(tilemap, (Vector2){entity->x + moveX, entity->y}, PLAYER_BODY_RADIUS, diagonalCell);
    entity->dia = diagonalCell;
    entity->front = frontCell;

    entity->x += moveX;
    entity->y += moveY;
}
