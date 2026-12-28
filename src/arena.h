#pragma once

#include <stdint.h>

#include "atlas.h"
#include "entity.h"
#include "fire.h"
#include "grid.h"
#include "raylib.h"
#include "tilemap.h"

#define ARENA_MAX_ENTITIES 64

typedef struct Arena {
    Tilemap tilemap;
    FireGrid fire_grid;

    // Slot 0 is reserved as the nil entity so a zeroed EntityHandle is always invalid.
    Entity entities[ARENA_MAX_ENTITIES];
    uint16_t generations[ARENA_MAX_ENTITIES];
    int entity_count;
} Arena;

// Returns a zeroed Arena if the map does not parse.
Arena arena_create(const char *map_text, uint8_t player_count);

EntityHandle arena_spawn_entity(Arena *arena, Entity entity);

Entity *arena_get_entity(Arena *arena, EntityHandle handle);

EntityHandle arena_create_handle(const Arena *arena, int index);

EntityHandle arena_handle_from_entity(const Arena *arena, const Entity *entity);

void arena_destroy_entity(Arena *arena, EntityHandle handle);

int arena_count_alive_players(const Arena* arena, int8_t* last_alive);

Vector2Int arena_pixel_size(const Arena* arena);

void arena_tick(Arena *arena, const uint8_t* player_buttons);

void arena_draw(const Arena *arena, const Atlas *atlas);
