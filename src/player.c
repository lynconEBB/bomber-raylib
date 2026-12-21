#include "player.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "bomb.h"
#include "entity.h"
#include "fire.h"
#include "grid.h"
#include "input.h"
#include "raylib.h"
#include "scene.h"
#include "tilemap.h"

#define PLAYER_START_SPEED 1.0f
#define PLAYER_START_BOMBS 4
#define PLAYER_INITIAL_FIRE_RANGE 2
#define PLAYER_SUBSTEPS 4
#define PLAYER_STEP_SIZE (1.0f / PLAYER_SUBSTEPS)
#define PLAYER_DIAGONAL_STEP_COST (PLAYER_STEP_SIZE * 1.41421356f)
// Pair of (1 nudge + 1 forward) moves sqrt(2)*STEP_SIZE; charging (sqrt(2)-1) keeps 100% speed around corners.
#define PLAYER_CORNER_NUDGE_COST (PLAYER_STEP_SIZE * 0.41421356f)
#define PLAYER_CORNER_THRESHOLD 4.0f

typedef struct StepResult {
    int assist;
    bool is_corner_nudge;
} StepResult;

Entity player_create(Vector2Int cell)
{
    return (Entity){
        .kind = ENTITY_PLAYER,
        .pos = grid_cell_to_px_center(cell),
        .max_bombs = PLAYER_START_BOMBS,
        .fire_range = 2
    };
}

void player_draw(const Entity *entity)
{
    DrawCircleLinesV(entity->pos, PLAYER_BODY_RADIUS, WHITE);
    DrawRectangleV((Vector2){ entity->pos.x - 1.0f, entity->pos.y - 1.0f }, (Vector2){ 2.0f, 2.0f }, WHITE);
}

static int sign(float value)
{
    return (value > 0.0f) - (value < 0.0f);
}

static Axis opposite_axis(Axis axis)
{
    return (axis == AXIS_X) ? AXIS_Y : AXIS_X;
}

static bool is_cell_solid_for_player(const Scene *scene, const Entity *player, Vector2Int cell)
{
    if (tilemap_is_solid(&scene->tilemap, cell))
        return true;

    if (!bomb_exists_at(scene, cell))
        return false;

    if (CheckCollisionCircleRec(player->pos, PLAYER_BODY_RADIUS, grid_cell_to_rect(cell)))
        return false;

    return true;
}

static bool is_circle_colliding_cell(const Scene *scene, const Entity *player, Vector2 next_pos, Vector2Int cell)
{
    if (!is_cell_solid_for_player(scene, player, cell))
        return false;

    return CheckCollisionCircleRec(next_pos, PLAYER_BODY_RADIUS, grid_cell_to_rect(cell));
}

static StepResult step_axis(Entity *entity, const Scene *scene, Axis axis, int dir, bool allow_corner_nudge, bool allow_lane_slide)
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

    bool front_blocked = is_circle_colliding_cell(scene, entity, next_pos, front_cell);
    bool diagonal_blocked = (perp_side != 0) && is_circle_colliding_cell(scene, entity, next_pos, diagonal_cell);

    if (!front_blocked && !diagonal_blocked) {
        entity->pos = next_pos;
        return (StepResult){ 0 };
    }

    // Front is open, only clipping the diagonal corner: nudge back toward cell center.
    if (allow_corner_nudge && !front_blocked && diagonal_blocked)
        return (StepResult){ .assist = -perp_side, .is_corner_nudge = true };

    // Front is blocked, diagonal lane is open: slide toward it if past the threshold.
    if (allow_lane_slide && front_blocked && !is_cell_solid_for_player(scene, entity, diagonal_cell) && fabsf(perp_diff) >= PLAYER_CORNER_THRESHOLD)
        return (StepResult){ .assist = perp_side, .is_corner_nudge = false };

    return (StepResult){ 0 };
}

int player_get_bombs_count(const Scene *scene, EntityHandle player)
{
    int count = 0;
    for (int index = 1; index < scene->entity_count; index++) {
        const Entity *entity = &scene->entities[index];
        if (entity->kind == ENTITY_BOMB && !entity->pending_destroy && entity_handle_equals(entity->owner, player))
            count++;
    }
    return count;
}

static void spawn_bomb(Scene *scene, Entity *player)
{
    EntityHandle player_handle = scene_handle_from_entity(scene, player);
    if (player_get_bombs_count(scene, player_handle) >= player->max_bombs)
        return;

    Vector2Int spawn_cell = grid_px_to_cell(player->pos);
    if (bomb_exists_at(scene, spawn_cell))
        return;

    scene_spawn_entity(scene, bomb_create(spawn_cell, player_handle, player->fire_range));
}

void player_move(Scene *scene, Entity *entity, uint8_t buttons)
{
    if (fire_is_burning_circle(&scene->fire_grid, entity->pos, PLAYER_BODY_RADIUS)) {
        scene_destroy_entity(scene, scene_handle_from_entity(scene, entity));
        return;
    }

    if ((buttons & BUTTON_BOMB) != 0)
        spawn_bomb(scene, entity);

    int move[2] = {
        [AXIS_X] = ((buttons & BUTTON_RIGHT) != 0) - ((buttons & BUTTON_LEFT) != 0),
        [AXIS_Y] = ((buttons & BUTTON_DOWN)  != 0) - ((buttons & BUTTON_UP)   != 0),
    };

    if (move[AXIS_X] == 0 && move[AXIS_Y] == 0) {
        entity->move_remainder = 0.0f;
        return;
    }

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

        StepResult res = step_axis(entity, scene, first, move[first], true, move[second] == 0);
        if (res.assist != 0) {
            step_axis(entity, scene, second, res.assist, false, false);
            corner_nudge = res.is_corner_nudge;
        } else {
            res = step_axis(entity, scene, second, move[second], move[first] == 0, move[first] == 0);
            if (res.assist != 0) {
                step_axis(entity, scene, first, res.assist, false, false);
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
}
