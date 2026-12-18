#pragma once

#include <stdint.h>

#include "grid.h"
#include "raylib.h"

typedef enum : uint8_t {
    ENTITY_NONE,
    ENTITY_PLAYER,
} EntityKind;

typedef enum : uint8_t {
    AXIS_X,
    AXIS_Y,
} Axis;

typedef struct {
    EntityKind kind;
    Vector2 pos;
    float move_remainder;
    Axis last_axis;
} Entity;
