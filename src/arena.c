#include "arena.h"

#include <stddef.h>
#include <stdint.h>

#include "atlas.h"
#include "bomb.h"
#include "entity.h"
#include "fire.h"
#include "grid.h"
#include "input.h"
#include "player.h"
#include "tilemap.h"

static void destroy_index(Arena *arena, int index)
{
    arena->entities[index] = (Entity){ 0 };
    arena->generations[index]++;
    if (arena->generations[index] == 0)
        arena->generations[index] = 1;
}

Arena arena_create(const char *map_text, uint8_t player_count)
{
    Arena arena = {
        .tilemap = tilemap_from_text(map_text),
    };
    arena.fire_grid.height = arena.tilemap.height;
    arena.fire_grid.width = arena.tilemap.width;

    if (arena.tilemap.width == 0)
        return (Arena){ 0 };

    for (int i = 0; i < player_count; i++) {
        Vector2Int spawn = arena.tilemap.spawns[i];
        arena_spawn_entity(&arena, player_create(spawn, i));
    }
    return arena;
}

EntityHandle arena_spawn_entity(Arena *arena, Entity entity)
{
    if (entity.kind == ENTITY_NONE)
        return (EntityHandle){ 0 };

    if (arena->entity_count == 0)
        arena->entity_count = 1;

    int slot = 0;
    for (int index = 1; index < arena->entity_count; index++) {
        if (arena->entities[index].kind == ENTITY_NONE) {
            slot = index;
            break;
        }
    }

    if (slot == 0) {
        if (arena->entity_count >= ARENA_MAX_ENTITIES)
            return (EntityHandle){ 0 };
        slot = arena->entity_count++;
    }

    if (arena->generations[slot] == 0)
        arena->generations[slot] = 1;

    arena->entities[slot] = entity;

    return (EntityHandle){
        .index = (uint16_t)slot,
        .generation = arena->generations[slot],
    };
}

Entity *arena_get_entity(Arena *arena, EntityHandle handle)
{
    if (handle.index == 0 || handle.index >= arena->entity_count)
        return NULL;
    if (arena->generations[handle.index] != handle.generation)
        return NULL;
    Entity *entity = &arena->entities[handle.index];
    return (entity->kind != ENTITY_NONE) ? entity : NULL;
}

EntityHandle arena_create_handle(const Arena *arena, int index)
{
    if (index <= 0 || index >= arena->entity_count)
        return (EntityHandle){ 0 };
    if (arena->entities[index].kind == ENTITY_NONE)
        return (EntityHandle){ 0 };
    return (EntityHandle){
        .index = (uint16_t)index,
        .generation = arena->generations[index],
    };
}

EntityHandle arena_handle_from_entity(const Arena *arena, const Entity *entity)
{
    if (entity == NULL)
        return (EntityHandle){ 0 };
    ptrdiff_t index = entity - arena->entities;
    if (index <= 0 || index >= arena->entity_count)
        return (EntityHandle){ 0 };
    return arena_create_handle(arena, (int)index);
}

void arena_destroy_entity(Arena *arena, EntityHandle handle)
{
    Entity *entity = arena_get_entity(arena, handle);
    if (entity != NULL)
        entity->pending_destroy = true;
}

static void tick_movement(Arena *arena, const uint8_t* player_buttons)
{
    for (int index = 1; index < arena->entity_count; index++) {
        Entity *entity = &arena->entities[index];
        if (entity->pending_destroy)
            continue;
        if (entity->kind == ENTITY_PLAYER)
            player_move(arena, entity, player_buttons[entity->player_index]);
    }
}

static void tick_cleanup(Arena *arena)
{
    for (int index = 1; index < arena->entity_count; index++) {
        if (arena->entities[index].pending_destroy)
            destroy_index(arena, index);
    }

    while (arena->entity_count > 1 && arena->entities[arena->entity_count - 1].kind == ENTITY_NONE) {
        arena->entity_count--;
    }
}

static void tick_bombs(Arena *arena)
{
    for (int index = 1; index < arena->entity_count; index++) {
        Entity *entity = &arena->entities[index];
        if (entity->pending_destroy)
            continue;

        if (entity->kind == ENTITY_BOMB)
            bomb_tick(arena, entity);
    }
}

static void tick_sprites(Arena *arena)
{
    for (int index = 1; index < arena->entity_count; index++) {
        Entity *entity = &arena->entities[index];
        if ((entity->flags & ENTITY_FLAG_ANIMATED) == 0 || entity->pending_destroy)
            continue;

        sprite_tick(&entity->sprite);
    }
}

Vector2Int arena_pixel_size(const Arena* arena)
{
    return (Vector2Int) {
        arena->tilemap.width * TILE_SIZE,
        arena->tilemap.height * TILE_SIZE,
    };
}

int arena_count_alive_players(const Arena* arena, int8_t* last_alive)
{
    int count = 0;
    int8_t found = -1;
    for (int i = 0; i < arena->entity_count; i++) {
        const Entity* entity = &arena->entities[i];
        if (entity->kind == ENTITY_PLAYER && !entity->pending_destroy && entity->state != PLAYER_STATE_DYING) {
            count++;
            found = entity->player_index;
        }
    }

    if (last_alive != NULL) 
        *last_alive = found;

    return count;
}

void arena_tick(Arena *arena, const uint8_t* player_buttons)
{
    fire_tick(&arena->fire_grid);
    tilemap_tick(&arena->tilemap);
    tick_bombs(arena);
    tick_movement(arena, player_buttons);
    tick_sprites(arena);
    tick_cleanup(arena);
}

static bool draws_before(const Entity *first, const Entity *second)
{
    int first_layer = (first->kind == ENTITY_PLAYER) ? 1 : 0;
    int second_layer = (second->kind == ENTITY_PLAYER) ? 1 : 0;
    if (first_layer != second_layer)
        return first_layer < second_layer;
    return first->pos.y < second->pos.y;
}

void arena_draw(const Arena *arena, const Atlas *atlas)
{
    uint16_t draw_order[ARENA_MAX_ENTITIES];
    int draw_count = 0;
    for (int index = 1; index < arena->entity_count; index++) {
        if (arena->entities[index].kind == ENTITY_NONE)
            continue;

        int pos = draw_count++;
        while (pos > 0 && draws_before(&arena->entities[index], &arena->entities[draw_order[pos - 1]])) {
            draw_order[pos] = draw_order[pos - 1];
            pos--;
        }
        draw_order[pos] = (uint16_t)index;
    }

    for (int order_index = 0; order_index < draw_count; order_index++) {
        const Entity *entity = &arena->entities[draw_order[order_index]];
        if ((entity->flags & ENTITY_FLAG_SPRITE) != 0) {
            sprite_draw(atlas, entity->sprite.id, entity->sprite.frame, entity->pos);
        }
        if (entity->kind == ENTITY_PLAYER)
            player_draw(entity);
    }
}
