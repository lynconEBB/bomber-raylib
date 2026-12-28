#pragma once

#include "raylib.h"
#include <stdint.h>

#define SPRITE_MAX_FRAMES 8

typedef enum : uint8_t {
    SPRITE_NONE,
    SPRITE_BOMB_PULSE,
    SPRITE_TILE_FLOOR,
    SPRITE_TILE_FLOOR_SHADOW,
    SPRITE_TILE_PILLAR,
    SPRITE_TILE_WALL,
    SPRITE_TILE_SOFT,
    SPRITE_TILE_BREAKING,
    SPRITE_PLAYER_IDLE_UP,
    SPRITE_PLAYER_IDLE_RIGHT,
    SPRITE_PLAYER_IDLE_DOWN,
    SPRITE_PLAYER_IDLE_LEFT,
    SPRITE_PLAYER_WALK_UP,
    SPRITE_PLAYER_WALK_RIGHT,
    SPRITE_PLAYER_WALK_DOWN,
    SPRITE_PLAYER_WALK_LEFT,
    SPRITE_PLAYER_DEATH,
    SPRITE_FIRE_CENTER,
    SPRITE_FIRE_HORIZONTAL,
    SPRITE_FIRE_VERTICAL,
    SPRITE_FIRE_TIP_UP,
    SPRITE_FIRE_TIP_DOWN,
    SPRITE_FIRE_TIP_LEFT,
    SPRITE_FIRE_TIP_RIGHT,
    SPRITE_MAX
} SpriteId;

typedef struct Atlas {
    Texture2D texture;
} Atlas;

typedef struct SpriteSheet {
    int16_t x, y;
    int16_t width, height;
    int8_t offset_y;
    uint8_t frame_count;
    uint8_t frame_ticks[SPRITE_MAX_FRAMES];
} SpriteSheet;

typedef struct Sprite {
    SpriteId id;
    uint8_t frame;
    uint8_t timer;
} Sprite;

Atlas atlas_load();

void atlas_unload(Atlas* atlas);

void sprite_set(Sprite* sprite, SpriteId id);

void sprite_tick(Sprite* sprite);

void sprite_draw(const Atlas* atlas, SpriteId id, uint8_t frame, Vector2 center);
