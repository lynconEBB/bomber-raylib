#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "entity.h"
#include "scene.h"

Entity bomb_create(Vector2Int cell, EntityHandle owner, uint8_t fire_range);

bool bomb_exists_at(const Scene *scene, Vector2Int cell);

void bomb_tick(Scene *scene, Entity *bomb);

void bomb_draw(const Entity *bomb);
