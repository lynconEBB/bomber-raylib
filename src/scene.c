#include "scene.h"

#include <stddef.h>
#include <stdio.h>

#include "atlas.h"
#include "bomb.h"
#include "entity.h"
#include "fire.h"
#include "input.h"
#include "player.h"
#include "tilemap.h"

static void destroy_index(Scene *scene, int index)
{
    scene->entities[index] = (Entity){ 0 };
    scene->generations[index]++;
    if (scene->generations[index] == 0)
        scene->generations[index] = 1;
}

Scene scene_create_arena(const char *map_text)
{
    Scene scene = {
        .tilemap = tilemap_from_text(map_text),
        .type = SCENE_ARENA,
    };
    scene.fire_grid.height = scene.tilemap.height;
    scene.fire_grid.width = scene.tilemap.width;

    if (scene.tilemap.width == 0)
        return (Scene){ 0 };

    if (scene.tilemap.spawn_count > 0) {
        Vector2Int spawn = scene.tilemap.spawns[0];
        scene_spawn_entity(&scene, player_create(spawn));
    }

    return scene;
}

EntityHandle scene_spawn_entity(Scene *scene, Entity entity)
{
    if (entity.kind == ENTITY_NONE)
        return (EntityHandle){ 0 };

    if (scene->entity_count == 0)
        scene->entity_count = 1;

    int slot = 0;
    for (int index = 1; index < scene->entity_count; index++) {
        if (scene->entities[index].kind == ENTITY_NONE) {
            slot = index;
            break;
        }
    }

    if (slot == 0) {
        if (scene->entity_count >= SCENE_MAX_ENTITIES)
            return (EntityHandle){ 0 };
        slot = scene->entity_count++;
    }

    if (scene->generations[slot] == 0)
        scene->generations[slot] = 1;

    scene->entities[slot] = entity;

    return (EntityHandle){
        .index = (uint16_t)slot,
        .generation = scene->generations[slot],
    };
}

Entity *scene_get_entity(Scene *scene, EntityHandle handle)
{
    if (handle.index == 0 || handle.index >= scene->entity_count)
        return NULL;
    if (scene->generations[handle.index] != handle.generation)
        return NULL;
    Entity *entity = &scene->entities[handle.index];
    return (entity->kind != ENTITY_NONE) ? entity : NULL;
}

EntityHandle scene_create_handle(const Scene *scene, int index)
{
    if (index <= 0 || index >= scene->entity_count)
        return (EntityHandle){ 0 };
    if (scene->entities[index].kind == ENTITY_NONE)
        return (EntityHandle){ 0 };
    return (EntityHandle){
        .index = (uint16_t)index,
        .generation = scene->generations[index],
    };
}

EntityHandle scene_handle_from_entity(const Scene *scene, const Entity *entity)
{
    if (entity == NULL)
        return (EntityHandle){ 0 };
    ptrdiff_t index = entity - scene->entities;
    if (index <= 0 || index >= scene->entity_count)
        return (EntityHandle){ 0 };
    return scene_create_handle(scene, (int)index);
}

void scene_destroy_entity(Scene *scene, EntityHandle handle)
{
    Entity *entity = scene_get_entity(scene, handle);
    if (entity != NULL)
        entity->pending_destroy = true;
}

static void tick_movement(Scene *scene, uint8_t buttons)
{
    for (int index = 1; index < scene->entity_count; index++) {
        Entity *entity = &scene->entities[index];
        if (entity->pending_destroy)
            continue;
        if (entity->kind == ENTITY_PLAYER)
            player_move(scene, entity, buttons);
    }
}

static void tick_cleanup(Scene *scene)
{
    for (int index = 1; index < scene->entity_count; index++) {
        if (scene->entities[index].pending_destroy)
            destroy_index(scene, index);
    }

    while (scene->entity_count > 1 && scene->entities[scene->entity_count - 1].kind == ENTITY_NONE) {
        scene->entity_count--;
    }
}

static void tick_bombs(Scene* scene) 
{
    for (int i = 1; i < scene->entity_count; i++) {
        Entity* entity = &scene->entities[i];
        if (entity->pending_destroy)
            continue;

        if (entity->kind == ENTITY_BOMB)
            bomb_tick(scene, entity);
    }
}

static void tick_sprites(Scene* scene)
{
    for (int i = 1; i < scene->entity_count; i++) {
        Entity* entity = &scene->entities[i];
        if ((entity->flags & ENTITY_FLAG_ANIMATED) == 0 || entity->pending_destroy)
            continue;

        sprite_tick(&entity->sprite);
    }
}

void scene_tick(Scene *scene, Input input)
{
    fire_tick(&scene->fire_grid);
    tilemap_tick(&scene->tilemap);

    // if ((input.buttons & MOUSE_LEFT) != 0) {
    //     tilemap_px_break_cell(&scene->tilemap, input.mouse_pos);
    // }

    tick_bombs(scene);
    tick_movement(scene, input.buttons);
    tick_sprites(scene);
    tick_cleanup(scene);
}

static bool draws_before(const Entity *first, const Entity *second)
{
    int first_layer = (first->kind == ENTITY_PLAYER) ? 1 : 0;
    int second_layer = (second->kind == ENTITY_PLAYER) ? 1 : 0;
    if (first_layer != second_layer)
        return first_layer < second_layer;
    return first->pos.y < second->pos.y;
}

void scene_draw(const Scene *scene, const Atlas *atlas)
{
    if (scene->type == SCENE_ARENA) {
        fire_draw(&scene->fire_grid);
    }

    uint16_t draw_order[SCENE_MAX_ENTITIES];
    int draw_count = 0;
    for (int index = 1; index < scene->entity_count; index++) {
        if (scene->entities[index].kind == ENTITY_NONE)
            continue;

        int pos = draw_count++;
        while (pos > 0 && draws_before(&scene->entities[index], &scene->entities[draw_order[pos - 1]])) {
            draw_order[pos] = draw_order[pos - 1];
            pos--;
        }
        draw_order[pos] = (uint16_t)index;
    }

    for (int order_index = 0; order_index < draw_count; order_index++) {
        const Entity *entity = &scene->entities[draw_order[order_index]];
        if ((entity->flags & ENTITY_FLAG_SPRITE) != 0) {
            sprite_draw(atlas, entity->sprite.id, entity->sprite.frame, entity->pos);
        }
        if (entity->kind == ENTITY_PLAYER)
            player_draw(entity);
    }
}
