#include "bomb.h"
#include "entity.h"
#include "grid.h"
#include "raylib.h"
#include "scene.h"

#define TICKS_TO_EXPLODE 126

Entity bomb_create(Vector2Int cell, EntityHandle owner)
{
    return (Entity) {
        .kind = ENTITY_BOMB,
        .pos = grid_cell_to_px_center(cell),
        .owner = owner,
        .counter = TICKS_TO_EXPLODE
    };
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

void bomb_tick(Scene* scene, Entity* bomb)
{
    bomb->counter--;
    if (bomb->counter == 0)
        scene_destroy_entity(scene, scene_handle_from_entity(scene, bomb));
}

void bomb_draw(const Entity* bomb)
{
    DrawPoly(bomb->pos, 6, 6, 0.0f, PINK);
    const char* text = TextFormat("%d", bomb->counter);
    DrawText(text, bomb->pos.x - 8, bomb->pos.y - 8, 6, BLACK);
}
