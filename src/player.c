#include "player.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "atlas.h"
#include "bomb.h"
#include "entity.h"
#include "fire.h"
#include "grid.h"
#include "input.h"
#include "raylib.h"
#include "arena.h"
#include "tilemap.h"

#define PLAYER_START_SPEED 1.0f
#define PLAYER_START_BOMBS 4
#define PLAYER_INITIAL_FIRE_RANGE 2

#define PLAYER_SUBSTEPS 4
#define PLAYER_STEP_SIZE (1.0f / PLAYER_SUBSTEPS)
#define PLAYER_DIAGONAL_STEP_COST (PLAYER_STEP_SIZE * 1.41421356f)
// Pair of (1 nudge + 1 forward) moves sqrt(2)*STEP_SIZE; charging (sqrt(2)-1) keeps 100% speed around corners.
#define PLAYER_CORNER_NUDGE_COST (PLAYER_STEP_SIZE * 0.41421356f)
#define PLAYER_CORNER_THRESHOLD 2.0f
#define DEBUG_DRAW_PLAYER_COLLIDER 1

static const SpriteId PLAYER_SPRITES[PLAYER_STATE_MAX][DIR_MAX] = {
    [PLAYER_STATE_IDLE] = {
        [DIR_DOWN]  = SPRITE_PLAYER_IDLE_DOWN,
        [DIR_UP]    = SPRITE_PLAYER_IDLE_UP,
        [DIR_LEFT]  = SPRITE_PLAYER_IDLE_LEFT,
        [DIR_RIGHT] = SPRITE_PLAYER_IDLE_RIGHT,
    },
    [PLAYER_STATE_WALK] = {
        [DIR_DOWN]  = SPRITE_PLAYER_WALK_DOWN,
        [DIR_UP]    = SPRITE_PLAYER_WALK_UP,
        [DIR_LEFT]  = SPRITE_PLAYER_WALK_LEFT,
        [DIR_RIGHT] = SPRITE_PLAYER_WALK_RIGHT,
    },
};

typedef struct StepResult {
    int assist;
    bool is_corner_nudge;
} StepResult;

Entity player_create(Vector2Int cell, uint8_t index)
{
    Entity player = {
        .kind = ENTITY_PLAYER,
        .player_index = index,
        .pos = grid_cell_to_px_center(cell),
        .flags = ENTITY_FLAG_ANIMATED | ENTITY_FLAG_SPRITE,
        .max_bombs = PLAYER_START_BOMBS,
        .fire_range = 2
    };
    sprite_set(&player.sprite, SPRITE_PLAYER_IDLE_DOWN);

    return player;
}

void player_draw(const Entity *entity)
{
    if (DEBUG_DRAW_PLAYER_COLLIDER) {
        DrawCircleLinesV(entity->pos, PLAYER_BODY_RADIUS, WHITE);
        DrawRectangleV((Vector2){ entity->pos.x - 1.0f, entity->pos.y - 1.0f }, (Vector2){ 2.0f, 2.0f }, WHITE);
    }
}

int player_get_bombs_count(const Arena *arena, EntityHandle player)
{
    int count = 0;
    for (int index = 1; index < arena->entity_count; index++) {
        const Entity *entity = &arena->entities[index];
        if (entity->kind == ENTITY_BOMB && !entity->pending_destroy && entity_handle_equals(entity->owner, player))
            count++;
    }
    return count;
}

static int sign(float value)
{
    return (value > 0.0f) - (value < 0.0f);
}

static Axis opposite_axis(Axis axis)
{
    return (axis == AXIS_X) ? AXIS_Y : AXIS_X;
}

static bool is_cell_solid_for_player(const Arena *arena, const Entity *player, Vector2Int cell)
{
    if (tilemap_is_solid(&arena->tilemap, cell))
        return true;

    if (!bomb_exists_at(arena, cell))
        return false;

    if (CheckCollisionCircleRec(player->pos, PLAYER_BODY_RADIUS, grid_cell_to_rect(cell)))
        return false;

    return true;
}

static bool is_circle_colliding_cell(const Arena *arena, const Entity *player, Vector2 next_pos, Vector2Int cell)
{
    if (!is_cell_solid_for_player(arena, player, cell))
        return false;

    return CheckCollisionCircleRec(next_pos, PLAYER_BODY_RADIUS, grid_cell_to_rect(cell));
}

static StepResult step_axis(Entity *entity, const Arena *arena, Axis axis, int dir, bool allow_corner_nudge, bool allow_lane_slide)
{
    if (dir == 0)
        return (StepResult){ 0 };

    Vector2Int cell = grid_px_to_cell(entity->pos);
    Vector2 cell_center = grid_cell_to_px_center(cell);

    float perp_diff = (axis == AXIS_X) ? (entity->pos.y - cell_center.y) : (entity->pos.x - cell_center.x);
    int perp_side = sign(perp_diff);

    float delta = (float)dir * PLAYER_STEP_SIZE;
    Vector2 next_pos = entity->pos;
    Vector2Int front_cell = cell;
    Vector2Int diagonal_cell = cell;

    if (axis == AXIS_X) {
        next_pos.x += delta;
        front_cell.x += dir;
        diagonal_cell.x += dir;
        diagonal_cell.y += perp_side;
    } else {
        next_pos.y += delta;
        front_cell.y += dir;
        diagonal_cell.y += dir;
        diagonal_cell.x += perp_side;
    }

    bool front_blocked = is_circle_colliding_cell(arena, entity, next_pos, front_cell);
    bool diagonal_blocked = (perp_side != 0) && is_circle_colliding_cell(arena, entity, next_pos, diagonal_cell);

    if (!front_blocked && !diagonal_blocked) {
        entity->pos = next_pos;
        return (StepResult){ 0 };
    }

    // Front is open, only clipping the diagonal corner: nudge back toward cell center.
    if (allow_corner_nudge && !front_blocked && diagonal_blocked)
        return (StepResult){ .assist = -perp_side, .is_corner_nudge = true };

    // Front is blocked, diagonal lane is open: slide toward it if past the threshold.
    if (allow_lane_slide && front_blocked && !is_cell_solid_for_player(arena, entity, diagonal_cell) && fabsf(perp_diff) >= PLAYER_CORNER_THRESHOLD)
        return (StepResult){ .assist = perp_side, .is_corner_nudge = false };

    return (StepResult){ 0 };
}


static void spawn_bomb(Arena *arena, Entity *player)
{
    EntityHandle player_handle = arena_handle_from_entity(arena, player);
    if (player_get_bombs_count(arena, player_handle) >= player->max_bombs)
        return;

    Vector2Int spawn_cell = grid_px_to_cell(player->pos);
    if (bomb_exists_at(arena, spawn_cell))
        return;

    arena_spawn_entity(arena, bomb_create(spawn_cell, player_handle, player->fire_range));
}

static Direction resolve_facing(Direction current, int move_x, int move_y, float dx, float dy)
{
    float abs_dx = fabsf(dx);
    float abs_dy = fabsf(dy);

    if (abs_dx > abs_dy)
        return (dx > 0.0f) ? DIR_RIGHT : DIR_LEFT;
    if (abs_dy > abs_dx)
        return (dy > 0.0f) ? DIR_DOWN : DIR_UP;

    if (dx != 0.0f) {
        Direction dir_x = (dx > 0.0f) ? DIR_RIGHT : DIR_LEFT;
        Direction dir_y = (dy > 0.0f) ? DIR_DOWN : DIR_UP;
        return (current == dir_x || current == dir_y) ? current : dir_x;
    }

    if (move_x != 0 && move_y == 0)
        return (move_x > 0) ? DIR_RIGHT : DIR_LEFT;
    if (move_y != 0 && move_x == 0)
        return (move_y > 0) ? DIR_DOWN : DIR_UP;
    if (move_x != 0 && move_y != 0) {
        Direction dir_x = (move_x > 0) ? DIR_RIGHT : DIR_LEFT;
        Direction dir_y = (move_y > 0) ? DIR_DOWN : DIR_UP;
        return (current == dir_x || current == dir_y) ? current : dir_x;
    }

    return current;
}

void player_move(Arena *arena, Entity *entity, uint8_t buttons)
{
    if (entity->state == PLAYER_STATE_DYING) {
        entity->counter--;
        if (entity->counter == 0) 
            arena_destroy_entity(arena, arena_handle_from_entity(arena, entity));
        return;
    }

    if (fire_is_burning_circle(&arena->fire_grid, entity->pos, PLAYER_BODY_RADIUS)) {
        entity->counter = 21;
        entity->state = PLAYER_STATE_DYING;
        sprite_set(&entity->sprite, SPRITE_PLAYER_DEATH);
        return;
    }

    if ((buttons & BUTTON_BOMB) != 0)
        spawn_bomb(arena, entity);

    int move[2] = {
        [AXIS_X] = ((buttons & BUTTON_RIGHT) != 0) - ((buttons & BUTTON_LEFT) != 0),
        [AXIS_Y] = ((buttons & BUTTON_DOWN)  != 0) - ((buttons & BUTTON_UP)   != 0),
    };

    if (move[AXIS_X] == 0 && move[AXIS_Y] == 0) {
        entity->move_remainder = 0.0f;
        entity->state = PLAYER_STATE_IDLE;
        sprite_set(&entity->sprite, PLAYER_SPRITES[entity->state][entity->facing]);
        return;
    }

    Vector2 start_pos = entity->pos;
    Vector2Int start_cell = grid_px_to_cell(entity->pos);
    Vector2 start_center = grid_cell_to_px_center(start_cell);
    float progress_x = (entity->pos.x - start_center.x) * (float)move[AXIS_X];
    float progress_y = (entity->pos.y - start_center.y) * (float)move[AXIS_Y];

    Axis first = (progress_y != progress_x)
        ? (progress_y > progress_x ? AXIS_Y : AXIS_X)
        : opposite_axis(entity->last_axis);
    Axis second = opposite_axis(first);

    entity->move_remainder += PLAYER_START_SPEED;

    while (entity->move_remainder >= PLAYER_STEP_SIZE) {
        Vector2 before = entity->pos;
        bool corner_nudge = false;

        StepResult res = step_axis(entity, arena, first, move[first], true, move[second] == 0);
        if (res.assist != 0) {
            step_axis(entity, arena, second, res.assist, false, false);
            corner_nudge = res.is_corner_nudge;
        } else {
            res = step_axis(entity, arena, second, move[second], move[first] == 0, move[first] == 0);
            if (res.assist != 0) {
                step_axis(entity, arena, first, res.assist, false, false);
                corner_nudge = res.is_corner_nudge;
            }
        }

        bool moved_x = (entity->pos.x != before.x);
        bool moved_y = (entity->pos.y != before.y);
        if (moved_x && moved_y) {
            entity->move_remainder -= PLAYER_DIAGONAL_STEP_COST;
        } else if (moved_x || moved_y) {
            entity->move_remainder -= corner_nudge ? PLAYER_CORNER_NUDGE_COST : PLAYER_STEP_SIZE;
        } else {
            entity->move_remainder = 0.0f;
            break;
        }
    }

    Vector2Int end_cell = grid_px_to_cell(entity->pos);
    if (move[AXIS_X] != 0 && move[AXIS_Y] == 0) {
        entity->last_axis = AXIS_X;
    } else if (move[AXIS_Y] != 0 && move[AXIS_X] == 0) {
        entity->last_axis = AXIS_Y;
    } else if (end_cell.x != start_cell.x && end_cell.y == start_cell.y) {
        entity->last_axis = AXIS_X;
    } else if (end_cell.y != start_cell.y && end_cell.x == start_cell.x) {
        entity->last_axis = AXIS_Y;
    }

    entity->state = PLAYER_STATE_WALK;
    entity->facing = resolve_facing(
        entity->facing,
        move[AXIS_X],
        move[AXIS_Y],
        entity->pos.x - start_pos.x,
        entity->pos.y - start_pos.y
    );
    sprite_set(&entity->sprite, PLAYER_SPRITES[entity->state][entity->facing]);
}
