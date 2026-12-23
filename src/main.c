#include "raylib.h"

#include "atlas.h"
#include "fire.h"
#include "input.h"
#include "maps.h"
#include "scene.h"
#include "tilemap.h"
#include "viewport.h"

#define TICKS_PER_SECOND 60
#define TICK_PERIOD_SECONDS (1.0 / TICKS_PER_SECOND)
#define MAX_TICKS_PER_FRAME 5

static const Color PANEL_COLOR = { 36, 28, 52, 255 };

static void draw_game(const Scene *scene, const Viewport *viewport, const Atlas *atlas, RenderTexture2D grid_target)
{
    BeginTextureMode(grid_target);
        ClearBackground(BLANK);
        if (scene->type == SCENE_ARENA) {
            tilemap_draw(&scene->tilemap, atlas);
            fire_draw(&scene->fire_grid, atlas);
        }
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
        DrawRectangleRec(viewport->screen, PANEL_COLOR);

        BeginMode2D(viewport->camera);
            // Negative height flips the OpenGL framebuffer vertically.
            Rectangle source = { 0, 0, (float)grid_target.texture.width, -(float)grid_target.texture.height };
            Rectangle dest = { 0, 0, (float)grid_target.texture.width, (float)grid_target.texture.height };
            DrawTexturePro(grid_target.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
            scene_draw(scene, atlas);
        EndMode2D();

        DrawFPS(10, 10);
    EndDrawing();
}

int main(void)
{
    Scene scene = scene_create_arena(MAP_PLAYGROUND.text);
    if (scene.tilemap.width == 0) {
        return 1;
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "BomberC");
    Atlas atlas = atlas_load();
    RenderTexture2D grid_target = LoadRenderTexture(
        scene.tilemap.width * TILE_SIZE,
        scene.tilemap.height * TILE_SIZE
    );
    SetTextureFilter(grid_target.texture, TEXTURE_FILTER_POINT);

    InputBuffer input = { 0 };
    double previous_time = GetTime();
    double accumulator = 0.0;

    while (!WindowShouldClose()) {
        Viewport viewport = viewport_compute(&scene);

        double now = GetTime();
        accumulator += now - previous_time;
        previous_time = now;
        if (accumulator > MAX_TICKS_PER_FRAME * TICK_PERIOD_SECONDS)
            accumulator = MAX_TICKS_PER_FRAME * TICK_PERIOD_SECONDS;

        input_poll(&input, &viewport);
        while (accumulator >= TICK_PERIOD_SECONDS) {
            scene_tick(&scene, input_take(&input));
            accumulator -= TICK_PERIOD_SECONDS;
        }

        draw_game(&scene, &viewport, &atlas, grid_target);
    }

    UnloadRenderTexture(grid_target);
    atlas_unload(&atlas);
    CloseWindow();

    return 0;
}
