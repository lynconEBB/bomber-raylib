#pragma once

#include <stdint.h>

#include "atlas.h"
#include "entity.h"
#include "fire.h"
#include "input.h"
#include "raylib.h"
#include "tilemap.h"

#define SCENE_MAX_ENTITIES 64

typedef enum : uint8_t {
    SCENE_NONE,
    SCENE_ARENA,
    SCENE_UI
} SceneType;

typedef struct Scene {
    Tilemap tilemap;
    SceneType type;
    FireGrid fire_grid;

    // Slot 0 is reserved as the nil entity so a zeroed EntityHandle is always invalid.
    Entity entities[SCENE_MAX_ENTITIES];
    uint16_t generations[SCENE_MAX_ENTITIES];
    int entity_count;
} Scene;

// Returns a zeroed Scene if the map does not parse.
Scene scene_create_arena(const char *map_text);

EntityHandle scene_spawn_entity(Scene *scene, Entity entity);

Entity *scene_get_entity(Scene *scene, EntityHandle handle);

EntityHandle scene_create_handle(const Scene *scene, int index);

EntityHandle scene_handle_from_entity(const Scene *scene, const Entity *entity);

void scene_destroy_entity(Scene *scene, EntityHandle handle);

void scene_tick(Scene *scene, Input input);

void scene_draw(const Scene *scene, const Atlas* atlas);
