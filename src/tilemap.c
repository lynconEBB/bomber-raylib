#include "tilemap.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "atlas.h"
#include "grid.h"
#include "raylib.h"

#define DEBUG_DRAW_SPAWNS 1

static int spawn_index(char c)
{
    if (c >= '1' && c < '1' + TILEMAP_MAX_SPAWNS) {
        return c - '1';
    }
    return -1;
}

static Tile tile_from_char(char c)
{
    if (c == '.' || spawn_index(c) >= 0)
        return (Tile){ .type = TILE_FLOOR, .sprite.id = SPRITE_TILE_FLOOR };

    switch (c) {
    case '@': return (Tile){ .type = TILE_HARD, .sprite.id = SPRITE_TILE_WALL };
    case '#': return (Tile){ .type = TILE_HARD, .sprite.id = SPRITE_TILE_PILLAR };
    case '+': return (Tile){ .type = TILE_SOFT, .sprite.id = SPRITE_TILE_SOFT };
    default:  return (Tile){ 0 };
    }
}

// Returns a zeroed size if the text is not a rectangle that fits in the grid.
static Vector2Int measure_text(const char *text)
{
    int width = (int)strcspn(text, "\n");
    int stride = width + 1;
    int length = (int)strlen(text);
    int height = length / stride;

    if (width == 0 || width > GRID_MAX_W || height > GRID_MAX_H) {
        fprintf(stderr, "tilemap: invalid size %dx%d (max %dx%d)\n", width, height, GRID_MAX_W, GRID_MAX_H);
        return (Vector2Int){ 0 };
    }

    for (int y = 0; y < height; y++) {
        if (text[y * stride + width] != '\n') {
            fprintf(stderr, "tilemap: line %d does not have %d columns\n", y + 1, width);
            return (Vector2Int){ 0 };
        }
    }

    if (length % stride != 0) {
        fprintf(stderr, "tilemap: last line is incomplete or missing its newline\n");
        return (Vector2Int){ 0 };
    }

    return (Vector2Int){ width, height };
}

Tilemap tilemap_from_text(const char *text)
{
    if (text == NULL)
        return (Tilemap){ 0 };

    Vector2Int size = measure_text(text);
    if (size.x == 0)
        return (Tilemap){ 0 };

    Tilemap tilemap = { .width = (int16_t)size.x, .height = (int16_t)size.y };
    bool spawn_seen[TILEMAP_MAX_SPAWNS] = { 0 };
    int highest_spawn = 0;

    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            char c = text[y * (size.x + 1) + x];

            Tile tile = tile_from_char(c);
            if (tile.sprite.id == SPRITE_NONE) {
                fprintf(stderr, "tilemap: invalid character (line %d, column %d)\n", y + 1, x + 1);
                return (Tilemap){ 0 };
            }
            tilemap.tiles[y][x] = tile;

            int spawn = spawn_index(c);
            if (spawn < 0)
                continue;
            if (spawn_seen[spawn]) {
                fprintf(stderr, "tilemap: duplicate spawn %c (line %d, column %d)\n", c, y + 1, x + 1);
                return (Tilemap){ 0 };
            }
            spawn_seen[spawn] = true;
            tilemap.spawns[spawn] = (Vector2Int){ x, y };
            tilemap.spawn_count++;
            if (spawn + 1 > highest_spawn)
                highest_spawn = spawn + 1;
        }
    }

    if (highest_spawn != tilemap.spawn_count) {
        fprintf(stderr, "tilemap: spawns must be numbered from 1 without gaps\n");
        return (Tilemap){ 0 };
    }

    return tilemap;
}

bool tilemap_in_bounds(const Tilemap *tilemap, Vector2Int cell)
{
    return cell.x >= 0 && cell.y >= 0 && cell.x < tilemap->width && cell.y < tilemap->height;
}

bool tilemap_px_in_bounds(const Tilemap *tilemap, Vector2 pos)
{
    return pos.x >= 0 && pos.y >= 0 && pos.x < tilemap->width * TILE_SIZE && pos.y < tilemap->height * TILE_SIZE;
}

TileType tilemap_get_type(const Tilemap *tilemap, Vector2Int cell)
{
    if (!tilemap_in_bounds(tilemap, cell)) {
        return TILE_HARD;
    }
    return tilemap->tiles[cell.y][cell.x].type;
}

TileType tilemap_px_get_type(const Tilemap *tilemap, Vector2 pos)
{
    if (!tilemap_px_in_bounds(tilemap, pos)) {
        return TILE_HARD;
    }
    return tilemap_get_type(tilemap, grid_px_to_cell(pos));
}

bool tilemap_is_solid(const Tilemap *tilemap, Vector2Int cell)
{
    return tilemap_get_type(tilemap, cell) != TILE_FLOOR;
}

bool tilemap_px_is_solid(const Tilemap *tilemap, Vector2 pos)
{
    return tilemap_px_get_type(tilemap, pos) != TILE_FLOOR;
}

bool tilemap_is_circle_colliding_cell(const Tilemap* tilemap, Vector2 pos, float radius, Vector2Int cell) 
{
    if (!tilemap_is_solid(tilemap, cell))
        return false;

    return CheckCollisionCircleRec(pos, radius, grid_cell_to_rect(cell));
}

void tilemap_break_cell(Tilemap* tilemap, Vector2Int cell)
{
    if (tilemap_get_type(tilemap, cell) != TILE_SOFT)
        return;

    Tile *tile = &tilemap->tiles[cell.y][cell.x];
    tile->type = TILE_BREAKING;
    tile->break_timer = TILE_BREAKING_TICKS;
    sprite_set(&tile->sprite, SPRITE_TILE_BREAKING);
}

void tilemap_px_break_cell(Tilemap* tilemap, Vector2 pos)
{
    Vector2Int cell = grid_px_to_cell(pos);
    tilemap_break_cell(tilemap, cell);
}

void tilemap_tick(Tilemap* tilemap)
{
    for (int16_t y = 0; y < tilemap->height; y++) {
        for (int16_t x = 0; x < tilemap->width; x++) {
            Tile* tile = &tilemap->tiles[y][x];
            if (tile->break_timer == 0)
                continue;

            sprite_tick(&tile->sprite);
            tile->break_timer--;
            if (tile->break_timer == 0) {
                tile->type = TILE_FLOOR;
                sprite_set(&tile->sprite, SPRITE_TILE_FLOOR);
            }
        }
    }
}

void tilemap_draw(const Tilemap *tilemap, const Atlas *atlas)
{
    for (int16_t y = 0; y < tilemap->height; y++) {
        for (int16_t x = 0; x < tilemap->width; x++) {
            const Tile *tile = &tilemap->tiles[y][x];
            Vector2 center = grid_cell_to_px_center((Vector2Int){ x, y });

            if (tile->type == TILE_BREAKING)
                sprite_draw(atlas, SPRITE_TILE_FLOOR, 0, center);
            sprite_draw(atlas, tile->sprite.id, tile->sprite.frame, center);
        }
    }

    if (DEBUG_DRAW_SPAWNS) {
        for (int spawn = 0; spawn < tilemap->spawn_count; spawn++) {
            Vector2Int spawn_cell = tilemap->spawns[spawn];
            Vector2 pos = grid_cell_to_px(spawn_cell);
            DrawText(TextFormat("%d", spawn + 1), (int)pos.x + 5, (int)pos.y + 3, 10, WHITE);
        }
    }
}
