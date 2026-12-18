#pragma once

#include <stdint.h>

#include "entity.h"
#include "tilemap.h"

#define PLAYER_BODY_RADIUS 7.8f

void player_draw(const Entity *entity);

void player_tick(Entity* entity, Tilemap* tilemap, uint8_t buttons);

Entity player_create(Vector2Int cell);
