#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "entity.h"
#include "arena.h"

Entity bomb_create(Vector2Int cell, EntityHandle owner, uint8_t fire_range);

bool bomb_exists_at(const Arena *arena, Vector2Int cell);

void bomb_tick(Arena *arena, Entity *bomb);

void bomb_draw(const Entity *bomb);
