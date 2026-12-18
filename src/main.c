#include <math.h>
#include "raylib.h"

#include "grid.h"
#include "input.h"
#include "maps.h"
#include "scene.h"
#include <stdio.h>

#define WINDOW_WIDTH 1366
#define WINDOW_HEIGHT 768
#define ASPECT_WIDTH 16.0f
#define ASPECT_HEIGHT 9.0f

#define TICKS_PER_SECOND 60
#define TICK_PERIOD_SECONDS (1.0 / TICKS_PER_SECOND)
// On a machine too slow to keep up, the game runs in slow motion instead of falling further behind every frame.
#define MAX_TICKS_PER_FRAME 5

static const Color PANEL_COLOR = { 36, 28, 52, 255 };

static Rectangle fit_rect(float contentWidth, float contentHeight, Rectangle bounds)
{
    float horizontalScale = bounds.width / contentWidth;
    float verticalScale = bounds.height / contentHeight;

    float scale = (horizontalScale < verticalScale)
        ? horizontalScale
        : verticalScale;

    float desiredWidth = contentWidth * scale;
    float desiredHeight = contentHeight * scale;

    float desiredX = bounds.x + (bounds.width - desiredWidth) * 0.5f;
    float desiredY = bounds.y + (bounds.height - desiredHeight) * 0.5f;

    return (Rectangle){ desiredX, desiredY, desiredWidth, desiredHeight };
}

static void draw_game(const Scene *scene)
{
    Rectangle window = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };
    Rectangle screen = fit_rect(ASPECT_WIDTH, ASPECT_HEIGHT, window);
    DrawRectangleRec(screen, PANEL_COLOR);

    float arena_width = (float)(scene->tilemap.width * TILE_SIZE);
    float arena_height = (float)(scene->tilemap.height * TILE_SIZE);
    Rectangle arena_rect = fit_rect(arena_width, arena_height, screen);

    Camera2D camera = {
        .offset = { arena_rect.x, arena_rect.y },
        .target = { 0, 0 },
        .zoom = arena_rect.width / arena_width,
    };

    BeginScissorMode(
        (int)floorf(arena_rect.x),
        (int)floorf(arena_rect.y),
        (int)ceilf(arena_rect.width),
        (int)ceilf(arena_rect.height)
    );
        BeginMode2D(camera);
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

    Input input = { 0 };
    double previous_time = GetTime();
    double accumulator = 0.0;

    while (!WindowShouldClose()) {

        double now = GetTime();
        accumulator += now - previous_time;
        previous_time = now;
        if (accumulator > MAX_TICKS_PER_FRAME * TICK_PERIOD_SECONDS)
            accumulator = MAX_TICKS_PER_FRAME * TICK_PERIOD_SECONDS;

        input_poll(&input);
        while (accumulator >= TICK_PERIOD_SECONDS) {
            scene_tick(&scene, input_take(&input));
            accumulator -= TICK_PERIOD_SECONDS;
        }

        BeginDrawing();
            ClearBackground(BLACK);
            draw_game(&scene);
            DrawFPS(10, 10);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
