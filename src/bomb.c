#include "bomb.h"
#include "atlas.h"
#include "entity.h"
#include "fire.h"
#include "grid.h"
#include "raylib.h"
#include "scene.h"
#include "tilemap.h"
#include <stdint.h>

#define TICKS_TO_EXPLODE 126
#define TICKS_CHAIN 2

Entity bomb_create(Vector2Int cell, EntityHandle owner, uint8_t fire_range)
{
    Entity bomb = {
        .kind = ENTITY_BOMB,
        .pos = grid_cell_to_px_center(cell),
        .flags = ENTITY_FLAG_ANIMATED | ENTITY_FLAG_SPRITE,
        .owner = owner,
        .counter = TICKS_TO_EXPLODE,
        .fire_range = fire_range
    };
    sprite_set(&bomb.sprite, SPRITE_BOMB_PULSE);

    return bomb;
}

bool bomb_exists_at(const Scene *scene, Vector2Int cell)
{
    for (int index = 1; index < scene->entity_count; index++) {
        const Entity *entity = &scene->entities[index];
        if (entity->kind != ENTITY_BOMB || entity->pending_destroy)
            continue;

        Vector2Int bomb_cell = grid_px_to_cell(entity->pos);
        if (bomb_cell.x == cell.x && bomb_cell.y == cell.y)
            return true;
    }
    return false;
}

static const Vector2Int DIRS[4] = {
    {  0, -1 }, // up
    {  0,  1 }, // down
    { -1,  0 }, // left
    {  1,  0 }, // right
};

 static const SpriteId FIRE_MID_SPRITES[4] = {
    SPRITE_FIRE_VERTICAL,
    SPRITE_FIRE_VERTICAL,
    SPRITE_FIRE_HORIZONTAL,
    SPRITE_FIRE_HORIZONTAL,
};

static const SpriteId FIRE_TIP_SPRITES[4] = {
    SPRITE_FIRE_TIP_UP,
    SPRITE_FIRE_TIP_DOWN,
    SPRITE_FIRE_TIP_LEFT,
    SPRITE_FIRE_TIP_RIGHT,
};

void bomb_tick(Scene* scene, Entity* bomb)
{
    bomb->counter--;
    if (bomb->counter > TICKS_CHAIN && fire_is_burning_cell(&scene->fire_grid, grid_px_to_cell(bomb->pos)))
        bomb->counter = TICKS_CHAIN;
    if (bomb->counter != 0)
        return;

    scene_destroy_entity(scene, scene_handle_from_entity(scene, bomb));

    Vector2Int center_cell = grid_px_to_cell(bomb->pos);
    fire_ignite_at(&scene->fire_grid, SPRITE_FIRE_CENTER, center_cell);

    for(uint8_t i = 0; i < 4; i++) {
        Vector2Int dir = DIRS[i];
        Vector2Int current_cell = center_cell;

        for (int step = 1; step <= bomb->fire_range; step++) {
            current_cell = Vector2IntAdd(current_cell, dir);
            TileType tile = tilemap_get_type(&scene->tilemap, current_cell);

            if (tile == TILE_HARD || tile == TILE_BREAKING)
                break;

            if (tile == TILE_SOFT) {
                tilemap_break_cell(&scene->tilemap, current_cell);
                break;
            }
            SpriteId sprite_id = (step == bomb->fire_range) 
                ? FIRE_TIP_SPRITES[i] 
                : FIRE_MID_SPRITES[i];

            if (bomb_exists_at(scene, current_cell)) {
                fire_ignite_at(&scene->fire_grid, SPRITE_NONE, current_cell);
                break;
            }
            if (fire_is_burning_cell(&scene->fire_grid, current_cell)) {
                SpriteId existing = fire_get_at(&scene->fire_grid, current_cell).sprite_id;
                if (existing == SPRITE_FIRE_CENTER || existing == FIRE_MID_SPRITES[i] || existing == FIRE_TIP_SPRITES[i])
                    break;
            }

            fire_ignite_at(&scene->fire_grid, sprite_id, current_cell);
        }
    }
}

void bomb_draw(const Entity* bomb)
{
    DrawPoly(bomb->pos, 6, 6, 0.0f, PINK);
    const char* text = TextFormat("%d", bomb->counter);
    DrawText(text, bomb->pos.x - 8, bomb->pos.y - 8, 6, BLACK);
}
