#include "raylib.h"

#include "game.h"
#include "atlas.h"
#include "input.h"
#include "viewport.h"

#define TICKS_PER_SECOND 60
#define TICK_PERIOD_SECONDS (1.0 / TICKS_PER_SECOND)
#define MAX_TICKS_PER_FRAME 5

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, "BomberC");
    SetExitKey(KEY_NULL);

    InputBuffer input = { 0 };
    Atlas atlas = atlas_load();
    Game game = game_create();

    double previous_time = GetTime();
    double accumulator = 0.0;

    game_start_match(&game);

    while (!WindowShouldClose()) {
        Viewport viewport = viewport_compute();

        double now = GetTime();
        accumulator += now - previous_time;
        previous_time = now;
        if (accumulator > MAX_TICKS_PER_FRAME * TICK_PERIOD_SECONDS)
            accumulator = MAX_TICKS_PER_FRAME * TICK_PERIOD_SECONDS;

        input_poll(&input, &viewport);
        while (accumulator >= TICK_PERIOD_SECONDS) {
            game_tick(&game, input_take(&input), &viewport);
            accumulator -= TICK_PERIOD_SECONDS;
        }
        game_draw(&game, &viewport, &atlas);
    }

    game_destroy(&game);
    atlas_unload(&atlas);

    CloseWindow();

    return 0;
}
