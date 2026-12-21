#include <math.h>
#include "raylib.h"

#include "maps.h"
#include "scene.h"
#include "input.h"
#include "viewport.h"
#include <stdio.h>


#define TICKS_PER_SECOND 60
#define TICK_PERIOD_SECONDS (1.0 / TICKS_PER_SECOND)
#define MAX_TICKS_PER_FRAME 5

static const Color PANEL_COLOR = { 36, 28, 52, 255 };

static void draw_game(const Scene* scene, const Viewport *viewport, const InputBuffer* input)
{
    DrawRectangleRec(viewport->screen, PANEL_COLOR);

    BeginScissorMode(
        (int)floorf(viewport->arena.x),
        (int)floorf(viewport->arena.y),
        (int)ceilf(viewport->arena.width),
        (int)ceilf(viewport->arena.height)
    );
        BeginMode2D(viewport->camera);
            scene_draw(scene);
        EndMode2D();
    EndScissorMode();
}


int main(void)
{
    Scene scene = scene_create_arena(MAP_PLAYGROUND.text);
    if (scene.tilemap.width == 0) {
        return 1;
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "BomberC");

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

        BeginDrawing();
            ClearBackground(BLACK);
            draw_game(&scene, &viewport, &input);
            DrawFPS(10, 10);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
