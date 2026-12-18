#pragma once

#include <stdint.h>

#include "entity.h"
#include "scene.h"

#define PLAYER_BODY_RADIUS 7.8f

void player_draw(const Entity *entity);

void player_move(Scene *scene, Entity *entity, uint8_t buttons);

Entity player_create(Vector2Int cell);

int player_get_bombs_count(const Scene *scene, EntityHandle player);
