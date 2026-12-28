#include "game.h"
#include "arena.h"
#include "atlas.h"
#include "fire.h"
#include "grid.h"
#include "input.h"
#include "maps.h"
#include "raylib.h"
#include "tilemap.h"
#include "viewport.h"
#include <stdint.h>

static const Color PANEL_COLOR = { 36, 28, 52, 255 };

Game game_create()
{
    return (Game) {
        .screen = GAME_SCREEN_SETUP,
        .config = (MatchConfig) { 
            .map = &MAP_CLASSIC,
            .player_count = 2,
            .wins_to_win = 3,
            .input_sources = {
                [0] = INPUT_SOURCE_KEYBOARD,
                [1] = INPUT_SOURCE_GAMEPAD_0,
            }
        },
    };
}

static void ensure_grid_target(Game *game, Vector2Int size)
{
    bool same_size = game->grid_target.id != 0
        && game->grid_target.texture.width == size.x
        && game->grid_target.texture.height == size.y;
    if (same_size)
        return;

    if (game->grid_target.id != 0)
        UnloadRenderTexture(game->grid_target);

    game->grid_target = LoadRenderTexture(size.x, size.y);
    SetTextureFilter(game->grid_target.texture,
    TEXTURE_FILTER_POINT);
}

void game_start_match(Game* game)
{
    game->screen = GAME_SCREEN_MATCH;
    game->match = (Match) {
        .phase = MATCH_PHASE_PLAYING, 
        .arena = arena_create(game->config.map->text, game->config.player_count),
    };

    ensure_grid_target(game, arena_pixel_size(&game->match.arena));
}

void game_tick(Game* game, Input input, Viewport* viewport)
{
    if (game->screen == GAME_SCREEN_MATCH)
    {
        uint8_t player_buttons[GAME_MAX_PLAYERS] = { 0 };
        for (int i = 0; i < game->config.player_count; i++) {
            player_buttons[i] = input_buttons_from_source(&input, game->config.input_sources[i]);
        }
        arena_tick(&game->match.arena, player_buttons);
    }
}

static void draw_match_grid(const Arena *arena, const Atlas *atlas, RenderTexture2D grid_target)
{
    if (grid_target.id == 0)
        return;

    BeginTextureMode(grid_target);
        ClearBackground(BLANK);
        tilemap_draw(&arena->tilemap, atlas);
        fire_draw(&arena->fire_grid, atlas);
    EndTextureMode();
}

static void draw_setup(const Game *game, const Viewport *viewport, const Atlas *atlas)
{
    (void)game;
    (void)atlas;

    BeginMode2D(viewport->camera);
    EndMode2D();
}

static void draw_match(const Game *game, const Viewport *viewport, const Atlas *atlas)
{
    const Arena *arena = &game->match.arena;
    Vector2Int pixel_size = arena_pixel_size(arena);
    Camera2D arena_camera = viewport_compute_arena_camera(
        viewport,
        (Vector2){ (float)pixel_size.x, (float)pixel_size.y }
    );

    BeginMode2D(arena_camera);
        // Negative height flips the OpenGL framebuffer vertically.
        Rectangle source = { 0, 0, (float)game->grid_target.texture.width, -(float)game->grid_target.texture.height };
        Rectangle dest = { 0, 0, (float)game->grid_target.texture.width, (float)game->grid_target.texture.height };
        DrawTexturePro(game->grid_target.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
        arena_draw(arena, atlas);
    EndMode2D();

    BeginMode2D(viewport->camera);
    EndMode2D();
}

void game_draw(const Game* game, const Viewport* viewport, Atlas* atlas)
{
    if (game->screen == GAME_SCREEN_MATCH) {
        draw_match_grid(&game->match.arena, atlas, game->grid_target);
    }

    BeginDrawing();
        ClearBackground(BLACK);
        DrawRectangleRec(viewport->screen, PANEL_COLOR);

        switch (game->screen) {
        case GAME_SCREEN_SETUP:
            draw_setup(game, viewport, atlas);
            break;
        case GAME_SCREEN_MATCH:
            draw_match(game, viewport, atlas);
            break;
        default:
            break;
        }

        DrawFPS(10, 10);
    EndDrawing();
}

void game_destroy(Game* game)
{
    if (game->grid_target.id != 0) {
        UnloadRenderTexture(game->grid_target);
        game->grid_target = (RenderTexture2D){ 0 };
    }
}
