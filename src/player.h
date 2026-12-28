#pragma once

#include <stdint.h>

#include "entity.h"
#include "arena.h"

#define PLAYER_BODY_RADIUS 7.0f

typedef enum : uint8_t {
    PLAYER_STATE_IDLE,
    PLAYER_STATE_WALK,
    PLAYER_STATE_MAX,
    PLAYER_STATE_DYING
} PlayerState;

void player_draw(const Entity *entity);

void player_move(Arena *arena, Entity *entity, uint8_t buttons);

Entity player_create(Vector2Int cell, uint8_t index);

int player_get_bombs_count(const Arena *arena, EntityHandle player);
