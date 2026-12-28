#include "atlas.h"
#include "raylib.h"
#include <stdint.h>

#define SPRITE_PADDING_PX 2
#define SPRITE_PLAYER_OFFSET -7

static const SpriteSheet SHEETS[SPRITE_MAX] = {
    [SPRITE_BOMB_PULSE] = { 
        .x =  0, .y =  272, 
        .width = 16, .height = 16, 
        .frame_count= 4,
        .frame_ticks = {20, 12, 16, 16}
    },
    [SPRITE_TILE_FLOOR] = { 
        .x = 0, .y = 290,
        .width = 16, .height = 16,
        .frame_count = 1
    },
    [SPRITE_TILE_FLOOR_SHADOW] = {
        .x = 18, .y = 290,
        .width = 16, .height = 16,
        .frame_count = 1
    },
    [SPRITE_TILE_PILLAR] = {
        .x = 36, .y = 290,
        .width = 16, .height = 16,
        .frame_count = 1
    },
    [SPRITE_TILE_WALL] = {
        .x = 54, .y = 290,
        .width = 16, .height = 16,
        .frame_count = 1
    },
    [SPRITE_TILE_SOFT] = {
        .x = 72, .y = 290,
        .width = 16, .height = 16,
        .frame_count = 1
    },
    [SPRITE_TILE_BREAKING] = {
        .x = 90, .y = 290,
        .width = 16, .height = 16,
        .frame_count = 6,
        .frame_ticks = {4, 4, 4, 4, 4, 4}
    },
    [SPRITE_PLAYER_IDLE_UP] = {
        .x = 34, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 1
    },
    [SPRITE_PLAYER_IDLE_RIGHT] = {
        .x = 170, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 1
    },
    [SPRITE_PLAYER_IDLE_DOWN] = {
        .x = 306, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 1
    },
    [SPRITE_PLAYER_IDLE_LEFT] = {
        .x = 442, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 1
    },
    [SPRITE_PLAYER_WALK_UP] = {
        .x = 0, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 4,
        .frame_ticks = {12, 8, 12, 8}
    },
    [SPRITE_PLAYER_WALK_RIGHT] = {
        .x = 136, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 4,
        .frame_ticks = {12, 8, 12, 8}
    },
    [SPRITE_PLAYER_WALK_DOWN] = {
        .x = 272, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 4,
        .frame_ticks = {12, 8, 12, 8}
    },
    [SPRITE_PLAYER_WALK_LEFT] = {
        .x = 408, .y = 136,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 4,
        .frame_ticks = {12, 8, 12, 8}
    },
    [SPRITE_PLAYER_DEATH] = {
        .x = 408, .y = 204,
        .width = 32, .height = 32,
        .offset_y = SPRITE_PLAYER_OFFSET,
        .frame_count = 4,
        .frame_ticks = {5, 5, 6, 6}
    },
    [SPRITE_FIRE_CENTER] = {
        .x = 90, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
    [SPRITE_FIRE_HORIZONTAL] = {
        .x = 144, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
    [SPRITE_FIRE_VERTICAL] = {
        .x = 198, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
    [SPRITE_FIRE_TIP_UP] = {
        .x = 252, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
    [SPRITE_FIRE_TIP_DOWN] = {
        .x = 306, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
    [SPRITE_FIRE_TIP_LEFT] = {
        .x = 360, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
    [SPRITE_FIRE_TIP_RIGHT] = {
        .x = 414, .y = 272,
        .width = 16, .height = 16,
        .frame_count = 3
    },
};

Atlas atlas_load()
{
    const char *path = TextFormat("%sassets/atlas.png", GetApplicationDirectory());
    Atlas atlas = {
        .texture = LoadTexture(path)
    };
    if (atlas.texture.id != 0)
         SetTextureFilter(atlas.texture, TEXTURE_FILTER_POINT);

    return atlas;
}

void atlas_unload(Atlas* atlas)
{
    if (atlas->texture.id != 0)
        UnloadTexture(atlas->texture);

    *atlas = (Atlas) { 0 };
}

void sprite_set(Sprite* sprite, SpriteId id) 
{
    if (sprite->id == id)
        return;

    sprite->id = id;
    sprite->frame = 0;
    sprite->timer = 0;
}

void sprite_tick(Sprite* sprite)
{
    if (sprite->id >= SPRITE_MAX || sprite->id == SPRITE_NONE)
        return;

    const SpriteSheet* sheet = &SHEETS[sprite->id];
    if (sheet->frame_count <= 1)
        return;

    uint8_t duration = sheet->frame_ticks[sprite->frame];
    if (duration == 0)
        return;

    sprite->timer++;
    if (sprite->timer >= duration) {
        sprite->timer = 0;
        sprite->frame = (sprite->frame + 1) % sheet->frame_count;
    }
}

void sprite_draw(const Atlas* atlas, SpriteId id, uint8_t frame, Vector2 center)
{
    if (atlas->texture.id == 0 || id == SPRITE_NONE || id >= SPRITE_MAX)
        return;

    SpriteSheet sheet = SHEETS[id];
    if (sheet.frame_count == 0)
        return;

    uint8_t index = frame % sheet.frame_count;
    const float inset = 0.01f;
    Rectangle source = {
        .x = (float)(sheet.x + (index * sheet.width) + (index * SPRITE_PADDING_PX)) + inset,
        .y = (float)sheet.y + inset,
        .width = (float)sheet.width - inset * 2.0f,
        .height = (float)sheet.height - inset * 2.0f,
    };
    Rectangle dest = {
        .x = center.x - sheet.width * 0.5f,
        .y = center.y - sheet.height * 0.5f + sheet.offset_y,
        .width = (float)sheet.width,
        .height = (float)sheet.height,
    };
    DrawTexturePro(atlas->texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
}
