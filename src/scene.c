#include "scene.h"
#include "entity.h"
#include "player.h"

Scene scene_create_arena(const char *map_text)
{
    Scene scene = {
        .tilemap = tilemap_from_text(map_text),
        .type = SCENE_ARENA,
    };

    if (scene.tilemap.width == 0) {
        return (Scene){ 0 };
    }

    if (scene.tilemap.spawn_count > 0) {
        GridPos spawn = scene.tilemap.spawns[0];
        scene.entities[0] = player_create(spawn.x, spawn.y);
    }

    return scene;
}

void scene_tick(Scene *scene, uint8_t buttons)
{
    for (int index = 0; index < SCENE_MAX_ENTITIES; index++) {
        Entity *entity = &scene->entities[index];
        if (entity->kind == ENTITY_PLAYER) {
            player_tick(entity, &scene->tilemap, buttons);
        }
    }
}

void scene_draw(const Scene *scene)
{
    if (scene->type == SCENE_ARENA)
        tilemap_draw(&scene->tilemap);

    for (int index = 0; index < SCENE_MAX_ENTITIES; index++) {
        const Entity *entity = &scene->entities[index];
        if (entity->kind == ENTITY_PLAYER)
            player_draw(entity);
    }
}
