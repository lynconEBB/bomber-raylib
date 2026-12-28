#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "atlas.h"
#include "raylib.h"

typedef enum : uint8_t {
    ENTITY_FLAG_NONE = 0,
    ENTITY_FLAG_SOLID = 1 << 0,
    ENTITY_FLAG_SPRITE = 1 << 1,
    ENTITY_FLAG_ANIMATED = 1 << 2
} EntityFlags;

typedef enum : uint8_t {
    ENTITY_NONE,
    ENTITY_PLAYER,
    ENTITY_BOMB
} EntityKind;

typedef enum : uint8_t {
    AXIS_X,
    AXIS_Y,
} Axis;

typedef enum : uint8_t {
    DIR_DOWN,
    DIR_UP,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_MAX,
} Direction;

typedef struct EntityHandle {
    uint16_t index;
    uint16_t generation;
} EntityHandle;

typedef struct Entity {
    EntityKind kind;
    uint32_t flags;
    bool pending_destroy;
    uint8_t player_index;

    Vector2 pos;
    float move_remainder;
    Axis last_axis;
    EntityHandle owner;
    uint8_t state;
    uint8_t facing;
    uint8_t counter;
    uint8_t max_bombs;
    uint8_t fire_range;
    Sprite sprite;
} Entity;

bool entity_handle_equals(EntityHandle first, EntityHandle second);
