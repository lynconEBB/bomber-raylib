#include "game.h"

#include "arena.h"
#include "atlas.h"
#include "grid.h"
#include "input.h"
#include "maps.h"
#include "match.h"
#include "raylib.h"
#include "viewport.h"

static const Color PANEL_COLOR = { 36, 28, 52, 255 };

Game game_create(void)
{
    return (Game){
        .screen = GAME_SCREEN_SETUP,
        .config = {
            .map = &MAP_CLASSIC,
            .player_count = 2,
            .wins_to_win = 3,
            .input_sources = {
                [0] = INPUT_SOURCE_KEYBOARD,
                [1] = INPUT_SOURCE_GAMEPAD_0,
            },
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
    SetTextureFilter(game->grid_target.texture, TEXTURE_FILTER_POINT);
}

void game_start_match(Game *game)
{
    game->screen = GAME_SCREEN_MATCH;
    game->match = match_create(&game->config);
    ensure_grid_target(game, arena_pixel_size(&game->match.arena));
}

void game_tick(Game *game, Input input, Viewport *viewport)
{
    (void)viewport;

    if (game->screen == GAME_SCREEN_MATCH) {
        match_tick(&game->match, &game->config, input);
    }
}

static void draw_setup(const Game *game, const Viewport *viewport, const Atlas *atlas)
{
    (void)game;
    (void)atlas;

    BeginMode2D(viewport->camera);
    EndMode2D();
}

void game_draw(const Game *game, const Viewport *viewport, Atlas *atlas)
{
    if (game->screen == GAME_SCREEN_MATCH) {
        match_draw_grid(&game->match, atlas, game->grid_target);
    }

    BeginDrawing();
        ClearBackground(BLACK);
        DrawRectangleRec(viewport->screen, PANEL_COLOR);

        switch (game->screen) {
        case GAME_SCREEN_SETUP:
            draw_setup(game, viewport, atlas);
            break;
        case GAME_SCREEN_MATCH:
            match_draw(&game->match, viewport, atlas, game->grid_target);
            break;
        default:
            break;
        }

        DrawFPS(10, 10);
    EndDrawing();
}

void game_destroy(Game *game)
{
    if (game->grid_target.id != 0) {
        UnloadRenderTexture(game->grid_target);
        game->grid_target = (RenderTexture2D){ 0 };
    }
}
