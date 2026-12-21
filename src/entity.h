#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "raylib.h"

typedef enum : uint8_t {
    ENTITY_NONE,
    ENTITY_PLAYER,
    ENTITY_BOMB
} EntityKind;

typedef enum : uint8_t {
    AXIS_X,
    AXIS_Y,
} Axis;

typedef struct EntityHandle {
    uint16_t index;
    uint16_t generation;
} EntityHandle;

typedef struct Entity {
    EntityKind kind;
    bool pending_destroy;
    Vector2 pos;
    float move_remainder;
    Axis last_axis;
    EntityHandle owner;
    uint8_t counter;
    uint8_t max_bombs;
    uint8_t fire_range;
} Entity;

bool entity_handle_equals(EntityHandle first, EntityHandle second);
