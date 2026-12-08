#pragma once

#include "grid.h"
#include <stdint.h>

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
    int16_t x, y;
    GridPos dia;
    GridPos front;
} Entity;
